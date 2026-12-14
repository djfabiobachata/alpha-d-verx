/*
  Offline test for the ALPHA D-VERX engine.

  1. Transparency: amount = 0  ->  output == input delayed by the reported latency.
  2. De-reverb:    synthetic "speech" bursts convolved with an exponential RIR;
                   the reverb tail energy in the gaps must drop substantially
                   while the burst energy is mostly preserved.
  3. Blind T60 estimate must land in a sensible range.
  4. No NaN / Inf, works at 44.1k, 48k, 96k and 192k, mono and stereo,
     with irregular block sizes.
*/

#include "../Source/DSP/DereverbEngine.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <random>
#include <vector>

using namespace alpha;

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { std::printf ("  FAIL: " __VA_ARGS__); std::printf ("\n"); ++failures; } \
                              else { std::printf ("  ok:   " __VA_ARGS__); std::printf ("\n"); } } while (0)

static std::vector<float> makeDry (double fs, double seconds, unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    const int n = (int) (fs * seconds);
    std::vector<float> x ((size_t) n, 0.0f);

    // 250 ms "syllables" of harmonic + noise content, followed by 450 ms silence
    const int period = (int) (0.7 * fs), on = (int) (0.25 * fs);
    for (int i = 0; i < n; ++i)
    {
        const int ph = i % period;
        if (ph >= on) continue;
        const float env = std::sin (3.14159265f * (float) ph / (float) on);
        const float f0  = 140.0f + 30.0f * (float) ((i / period) % 3);
        float s = 0.0f;
        for (int h = 1; h <= 25; ++h)
            s += std::sin (2.0f * 3.14159265f * f0 * (float) h * (float) i / (float) fs) / (float) h;
        x[(size_t) i] = 0.25f * env * (s * 0.6f + 0.15f * uni (rng));
    }
    return x;
}

static std::vector<float> makeRir (double fs, float t60, unsigned seed)
{
    std::mt19937 rng (seed);
    std::normal_distribution<float> nd (0.0f, 1.0f);
    const int n = (int) (fs * t60 * 1.2);
    std::vector<float> h ((size_t) n, 0.0f);
    h[0] = 1.0f;
    const float decay = 3.0f * std::log (10.0f) / (t60 * (float) fs);   // amplitude decay
    const int pre = (int) (0.005 * fs);
    for (int i = pre; i < n; ++i)
        h[(size_t) i] += 0.08f * nd (rng) * std::exp (-decay * (float) i);
    return h;
}

static std::vector<float> convolve (const std::vector<float>& x, const std::vector<float>& h)
{
    // FFT convolution via JUCE
    const size_t outLen = x.size() + h.size() - 1;
    int order = 1; while ((size_t) (1 << order) < outLen) ++order;
    const int N = 1 << order;
    juce::dsp::FFT f (order);
    std::vector<float> a ((size_t) N * 2, 0.0f), b ((size_t) N * 2, 0.0f);
    std::copy (x.begin(), x.end(), a.begin());
    std::copy (h.begin(), h.end(), b.begin());
    f.performRealOnlyForwardTransform (a.data(), true);
    f.performRealOnlyForwardTransform (b.data(), true);
    for (int k = 0; k <= N / 2; ++k)
    {
        const float re = a[2*k] * b[2*k] - a[2*k+1] * b[2*k+1];
        const float im = a[2*k] * b[2*k+1] + a[2*k+1] * b[2*k];
        a[2*k] = re; a[2*k+1] = im;
    }
    std::fill (a.begin() + N + 2, a.end(), 0.0f);
    f.performRealOnlyInverseTransform (a.data());
    std::vector<float> y (a.begin(), a.begin() + (long) x.size());
    return y;
}

static void runEngine (DereverbEngine& e, std::vector<std::vector<float>>& chans, unsigned seed)
{
    std::mt19937 rng (seed);
    std::uniform_int_distribution<int> blk (1, 1100);
    const int n = (int) chans[0].size();
    int pos = 0;
    std::vector<float*> ptrs (chans.size());
    while (pos < n)
    {
        const int b = std::min (blk (rng), n - pos);
        for (size_t c = 0; c < chans.size(); ++c) ptrs[c] = chans[c].data() + pos;
        e.process (ptrs.data(), (int) chans.size(), b);
        pos += b;
    }
}

static double energy (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0.0;
    for (size_t i = a; i < std::min (b, x.size()); ++i) s += (double) x[i] * x[i];
    return s;
}

// ---- recovery from NaN / Inf ------------------------------------------------------------
// 4 s of a 220 Hz sine; at 2 s one bad block (NaN / Inf / huge) and/or a poisoned engine
// state. Returns the output peak in the last second; -1 if a non-finite value came out.
static double poisonRun (double fs, int block, bool poisonInput, std::function<void (DereverbEngine&)> poisonState)
{
    DereverbEngine e;
    e.prepare (fs, 2);
    EngineParams p; p.amount = 0.7f;
    e.setParams (p);
    const int total = (int) (fs * 4.0), poisonAt = ((int) (fs * 2.0) / block) * block;
    std::vector<std::vector<float>> b (2, std::vector<float> ((size_t) total));
    for (int i = 0; i < total; ++i)
        b[0][(size_t) i] = b[1][(size_t) i] = 0.3f * (float) std::sin (6.283185307 * 220.0 * i / fs);
    if (poisonInput)
        for (auto& c : b)
        {
            c[(size_t) poisonAt]     = std::numeric_limits<float>::quiet_NaN();
            c[(size_t) poisonAt + 1] = std::numeric_limits<float>::infinity();
            c[(size_t) poisonAt + 2] = -std::numeric_limits<float>::infinity();
            c[(size_t) poisonAt + 3] = 1.0e30f;
        }
    float* ptr[2];
    double peak = 0.0;
    bool finite = true;
    for (int pos = 0; pos < total; pos += block)
    {
        const int len = std::min (block, total - pos);
        if (pos == poisonAt && poisonState) poisonState (e);
        ptr[0] = b[0].data() + pos; ptr[1] = b[1].data() + pos;
        e.process (ptr, 2, len);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < len; ++i)
            {
                const float v = ptr[c][i];
                if (! std::isfinite (v)) finite = false;
                else if (pos + i >= (int) (fs * 3.0)) peak = std::max (peak, (double) std::abs (v));
            }
    }
    return finite ? peak : -1.0;
}

static double dbRatio (double a, double b) { return 20.0 * std::log10 (std::max (a, 1.0e-12) / std::max (b, 1.0e-12)); }


int main()
{
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        std::printf ("== fs = %.0f ==\n", fs);

        // ---------- 1. transparency ----------
        {
            DereverbEngine e;
            e.prepare (fs, 2);
            EngineParams p; p.amount = 0.0f; p.presence = 0.0f;
            e.setParams (p);

            auto dry = makeDry (fs, 3.0, 1);
            std::vector<std::vector<float>> ch { dry, dry };
            for (auto& v : ch[1]) v *= -0.5f;
            runEngine (e, ch, 7);

            const int L = e.getLatencySamples();
            double err = 0.0, ref = 0.0;
            for (size_t i = (size_t) L + 4096; i < dry.size(); ++i)
            {
                const double d = ch[0][i] - dry[i - (size_t) L];
                err += d * d; ref += (double) dry[i - (size_t) L] * dry[i - (size_t) L];
            }
            const double snr = 10.0 * std::log10 (ref / (err + 1e-30));
            CHECK (snr > 60.0, "transparency SNR at amount=0: %.1f dB (latency %d)", snr, L);
        }

        // ---------- 2/3. de-reverb ----------
        for (float t60 : { 0.5f, 1.2f })
        {
            DereverbEngine e;
            e.prepare (fs, 1);
            EngineParams p; p.amount = 1.0f; p.presence = 0.0f;
            e.setParams (p);

            auto dry = makeDry (fs, 14.0, 3);
            auto wet = convolve (dry, makeRir (fs, t60, 5));
            std::vector<std::vector<float>> ch { wet };
            runEngine (e, ch, 11);
            const auto& out = ch[0];
            const size_t L = (size_t) e.getLatencySamples();

            bool finite = true;
            for (float v : out) finite = finite && std::isfinite (v);
            CHECK (finite, "output finite");

            // analyse last 7 seconds: gaps (80..450 ms after burst end) vs bursts
            const size_t period = (size_t) (0.7 * fs), on = (size_t) (0.25 * fs);
            double gapIn = 0, gapOut = 0, burstIn = 0, burstOut = 0;
            for (size_t start = (size_t) (7.0 * fs); start + period < wet.size() - L; start += period)
            {
                start -= start % period;
                const size_t g0 = start + on + (size_t) (0.08 * fs), g1 = start + period;
                gapIn  += energy (wet, g0, g1);
                gapOut += energy (out, g0 + L, g1 + L);
                burstIn  += energy (wet, start, start + on);
                burstOut += energy (out, start + L, start + on + L);
            }
            const double gapRed   = 10.0 * std::log10 (gapOut / gapIn);
            const double burstRed = 10.0 * std::log10 (burstOut / burstIn);
            CHECK (gapRed < -8.0,   "T60 %.1fs: reverb tail reduction %.1f dB", t60, gapRed);
            CHECK (burstRed > -6.0, "T60 %.1fs: direct/burst change   %.1f dB", t60, burstRed);
            const float est = e.getEstimatedT60();
            CHECK (est > t60 * 0.4f && est < t60 * 2.0f, "T60 %.1fs: blind estimate %.2f s", t60, est);
        }
    }

    std::printf ("== Recovery from NaN / Inf (the plug-in must not stay silent)\n");
    {
        const double fs = 48000.0;
        for (int block : { 64, 512 })
        {
            const double clean = poisonRun (fs, block, false, {});
            const double bad = poisonRun (fs, block, true, {});
            CHECK (bad >= 0.0, "output stays finite after a NaN/Inf input block (block %d)", block);
            CHECK (bad > 0.0 && std::abs (dbRatio (bad, clean)) < 1.0,
                   "level back to normal after a NaN/Inf input block (block %d: %.4f, clean run %.4f)", block, bad, clean);
        }
        const double clean = poisonRun (fs, 256, false, {});
        const double bad = poisonRun (fs, 256, false, [] (DereverbEngine& e) { e.debugPoisonForTests(); });
        CHECK (bad >= 0.0, "output stays finite with a NaN in the reverb estimate");
        CHECK (bad > 0.0 && std::abs (dbRatio (bad, clean)) < 1.0,
               "level back to normal after a NaN in the reverb estimate (%.4f, clean run %.4f)", bad, clean);
    }


    std::printf (failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
