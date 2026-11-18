// Objective benchmark: SDR of output vs. latency-aligned dry voice, tail reduction, voice preservation.
#include "../Source/DSP/DereverbEngine.h"
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <random>
#include <vector>
using namespace alpha;

static std::vector<float> makeDry (double fs, double sec, unsigned seed)
{
    std::mt19937 rng (seed); std::uniform_real_distribution<float> uni (-1, 1);
    const int n = (int) (fs * sec); std::vector<float> x (n, 0.0f);
    // syllables of varying length/pitch with consonant-like noise onsets
    int i = 0; std::uniform_int_distribution<int> len ((int)(0.12*fs), (int)(0.35*fs)), gap ((int)(0.04*fs), (int)(0.45*fs));
    std::uniform_real_distribution<float> f0d (110, 240);
    while (i < n) {
        int L = len (rng); float f0 = f0d (rng); int cons = (int)(0.025*fs);
        for (int j = 0; j < L && i + j < n; ++j) {
            float env = std::sin (3.14159f * j / L); float s = 0;
            float f = f0 * (1.0f + 0.08f * j / L);
            for (int h = 1; h <= 30; ++h) { float fh = f*h; if (fh > fs*0.45) break; s += std::sin (2*3.14159f*fh*(i+j)/(float)fs) / h * (h < 6 ? 1.0f : 0.6f); }
            float noise = j < cons ? uni (rng) * 0.8f * (1.0f - (float)j/cons) : uni (rng) * 0.04f;
            x[i + j] = 0.22f * (env * s * 0.6f + noise);
        }
        i += L + gap (rng);
    }
    return x;
}
static std::vector<float> makeRir (double fs, float t60, float drrScale, unsigned seed)
{
    std::mt19937 rng (seed); std::normal_distribution<float> nd (0, 1);
    int n = (int)(fs * t60 * 1.2); std::vector<float> h (n, 0.0f); h[0] = 1.0f;
    float dec = 3.0f * std::log (10.0f) / (t60 * (float) fs);
    // a few discrete early reflections
    for (int r = 0; r < 6; ++r) { int d = (int)((0.004 + 0.006*r) * fs); h[d] += 0.5f * drrScale * (rng()%2 ? 1 : -1) * std::exp (-dec * d); }
    for (int j = (int)(0.004*fs); j < n; ++j) h[j] += 0.08f * drrScale * nd (rng) * std::exp (-dec * j);
    return h;
}
static std::vector<float> conv (const std::vector<float>& x, const std::vector<float>& h)
{
    size_t outLen = x.size() + h.size(); int order = 1; while ((size_t)(1 << order) < outLen) ++order; int N = 1 << order;
    juce::dsp::FFT f (order); std::vector<float> a (2*N, 0), b (2*N, 0);
    std::copy (x.begin(), x.end(), a.begin()); std::copy (h.begin(), h.end(), b.begin());
    f.performRealOnlyForwardTransform (a.data(), true); f.performRealOnlyForwardTransform (b.data(), true);
    for (int k = 0; k <= N/2; ++k) { float re = a[2*k]*b[2*k]-a[2*k+1]*b[2*k+1], im = a[2*k]*b[2*k+1]+a[2*k+1]*b[2*k]; a[2*k]=re; a[2*k+1]=im; }
    std::fill (a.begin()+N+2, a.end(), 0.0f); f.performRealOnlyInverseTransform (a.data());
    return std::vector<float> (a.begin(), a.begin() + x.size());
}
// SDR with optimal scaling, in 20 ms segments where dry is active vs everything
static double sdr (const std::vector<float>& ref, const std::vector<float>& est, size_t from)
{
    double rr = 0, re = 0; for (size_t i = from; i < ref.size(); ++i) { rr += (double)ref[i]*ref[i]; re += (double)ref[i]*est[i]; }
    double a = re / rr, err = 0, sig = 0; for (size_t i = from; i < ref.size(); ++i) { double d = est[i] - a*ref[i]; err += d*d; sig += a*a*ref[i]*ref[i]; }
    return 10*std::log10 (sig/err);
}
// log-spectral distance (dB) over frames where the dry voice is active, plus the
// 'tail' energy ratio (output vs input) in frames where dry voice is silent.
static void spectralMetrics (const std::vector<float>& ref, const std::vector<float>& est, const std::vector<float>& wet,
                             size_t from, double& lsd, double& tailRed)
{
    const int order = 10, N = 1 << order, H = N / 4; juce::dsp::FFT f (order);
    std::vector<float> w (N); for (int i = 0; i < N; ++i) w[i] = 0.5f - 0.5f * std::cos (2*3.14159265f*i/N);
    double maxE = 0; std::vector<double> frE;
    for (size_t s = from; s + N < ref.size(); s += H) { double e = 0; for (int i = 0; i < N; ++i) e += (double)ref[s+i]*ref[s+i]; frE.push_back (e); maxE = std::max (maxE, e); }
    double lsdSum = 0; int lsdN = 0; double tIn = 0, tOut = 0; size_t fi = 0;
    std::vector<float> a (2*N), b (2*N), c (2*N);
    for (size_t s = from; s + N < ref.size(); s += H, ++fi) {
        double e = frE[fi];
        if (e > maxE * 1e-3) {
            std::fill (a.begin(), a.end(), 0.f); std::fill (b.begin(), b.end(), 0.f);
            for (int i = 0; i < N; ++i) { a[i] = ref[s+i]*w[i]; b[i] = est[s+i]*w[i]; }
            f.performFrequencyOnlyForwardTransform (a.data(), true); f.performFrequencyOnlyForwardTransform (b.data(), true);
            double acc = 0; int m = 0; for (int k = 2; k < N/2; ++k) { double ra = 20*std::log10 (a[k]+1e-4), rb = 20*std::log10 (b[k]+1e-4); acc += (ra-rb)*(ra-rb); ++m; }
            lsdSum += std::sqrt (acc / m); ++lsdN;
        } else if (e < maxE * 1e-6) {
            for (int i = 0; i < N; ++i) { tIn += (double)wet[s+i]*wet[s+i]; tOut += (double)est[s+i]*est[s+i]; }
        }
    }
    lsd = lsdSum / std::max (1, lsdN); tailRed = 10*std::log10 ((tOut+1e-12)/(tIn+1e-12));
}
int main()
{
#if 1
    auto& t = engineTuning();
    auto env = [] (const char* n, float d) { const char* v = std::getenv (n); return v ? (float) std::atof (v) : d; };
    t.kappaMin = env ("KMIN", t.kappaMin); t.kappaMax = env ("KMAX", t.kappaMax); t.overSub = env ("OS", t.overSub);
    t.onsetRatio = env ("ONR", t.onsetRatio); t.onsetFloor = env ("ONF", t.onsetFloor);
    t.mnThreshold = env ("MNT", t.mnThreshold); t.mnWidth = env ("MNW", t.mnWidth); t.percentile = env ("PCT", t.percentile);
    t.useRecursive = env ("REC", 1) > 0.5f; t.minPriori = env ("MINP", t.minPriori); t.offsetZeta = env ("OZ", t.offsetZeta); t.fastRelease = env ("FR", t.fastRelease); t.useOffsetRelease = env ("OFR", 1) > 0.5f; t.gainLaw = (int) env ("GL", 0); t.berouti = env ("BER", t.berouti); t.attackSec = env ("ATT", t.attackSec); t.decayWindow = env ("DW", t.decayWindow); t.alphaDialog = env ("ADD", t.alphaDialog); t.alphaVocal = env ("ADV", t.alphaVocal); t.useOnset = env ("ONS", 1) > 0.5f; t.useMusicalNoise = env ("MN", 1) > 0.5f;
#endif
    const double fs = 48000; double tot = 0, totL = 0, totT = 0; int cnt = 0;
    for (int vocal = 0; vocal < 2; ++vocal)
    for (float t60 : { 0.4f, 0.8f, 1.5f })
    for (float drr : { 0.15f, 0.35f, 0.8f })   // close mic .. distant mic
    {
        auto dry = makeDry (fs, 16, 3 + (unsigned)(t60*10));
        auto wet = conv (dry, makeRir (fs, t60, drr, 5));
        if (std::getenv ("ORACLE")) {
            // oracle Wiener mask with known dry/wet, same STFT as the engine
            const int N = 2048, H = 512; juce::dsp::FFT f (11); std::vector<float> w (N), o (wet.size() + N, 0.0f);
            for (int i = 0; i < N; ++i) w[i] = std::sqrt (0.5f - 0.5f * std::cos (2*3.14159265f*i/N));
            std::vector<float> A (2*N), B (2*N);
            for (size_t s0 = 0; s0 + N < wet.size(); s0 += H) {
                std::fill (A.begin(), A.end(), 0.f); std::fill (B.begin(), B.end(), 0.f);
                for (int i = 0; i < N; ++i) { A[i] = wet[s0+i]*w[i]; B[i] = dry[s0+i]*w[i]; }
                f.performRealOnlyForwardTransform (A.data(), true); f.performRealOnlyForwardTransform (B.data(), true);
                for (int k = 0; k <= N/2; ++k) {
                    float pd = B[2*k]*B[2*k]+B[2*k+1]*B[2*k+1];
                    float rr = A[2*k]-B[2*k], ri = A[2*k+1]-B[2*k+1]; float pr = rr*rr+ri*ri;
                    float g = pd / (pd + pr + 1e-20f); A[2*k] *= g; A[2*k+1] *= g; }
                std::fill (A.begin()+N+2, A.end(), 0.f); f.performRealOnlyInverseTransform (A.data());
                for (int i = 0; i < N; ++i) o[s0+i] += A[i]*w[i]*0.5f;
            }
            std::vector<float> dref (dry.begin(), dry.end()), oref (o.begin(), o.begin() + dry.size());
            size_t from = (size_t)(4*fs); double lsdIn, lsdOut, d2, tail;
            spectralMetrics (dref, wet, wet, from, lsdIn, d2); spectralMetrics (dref, oref, wet, from, lsdOut, tail);
            double sIn = sdr (dref, wet, from), sOut = sdr (dref, oref, from);
            std::printf ("ORACLE T60 %.1f DRRx%.2f SDR %+5.2f  LSD %+5.2f tail %.1f\n", t60, drr, sOut-sIn, lsdIn-lsdOut, tail);
            tot += sOut - sIn; ++cnt; totL += lsdIn - lsdOut; totT += tail; continue;
        }
        DereverbEngine e; e.prepare (fs, 1); EngineParams p; p.amount = 1.0f; p.presence = 0.0f; p.vocalMode = vocal; p.tail = (float) std::atof (std::getenv ("TAIL") ? std::getenv ("TAIL") : "0.35"); p.early = (float) std::atof (std::getenv ("EARLY") ? std::getenv ("EARLY") : "0.4"); e.setParams (p);
        std::vector<float> out = wet; float* ptr = out.data(); int pos = 0;
        while (pos < (int) out.size()) { int b = std::min (512, (int) out.size() - pos); float* pp = ptr + pos; e.process (&pp, 1, b); pos += b; }
        int L = e.getLatencySamples();
        std::vector<float> al (dry.size(), 0.0f), wl (dry.size(), 0.0f);
        for (size_t i = 0; i + L < out.size(); ++i) al[i] = out[i + L];
        size_t from = (size_t)(4*fs);
        std::vector<float> dref (dry.begin(), dry.end() - L), aref (al.begin(), al.end() - L), wref (wet.begin(), wet.end() - L);
        double sIn = sdr (dref, wref, from), sOut = sdr (dref, aref, from);
        double lsdIn, lsdOut, dummy, tail;
        spectralMetrics (dref, wref, wref, from, lsdIn, dummy);
        spectralMetrics (dref, aref, wref, from, lsdOut, tail);
        std::printf ("%s T60 %.1f DRRx%.2f SDR %6.2f->%6.2f (%+5.2f)  LSD %5.2f->%5.2f  tail %6.1f dB  T60est %.2f\n", vocal ? "VOC" : "DLG", t60, drr, sIn, sOut, sOut - sIn, lsdIn, lsdOut, tail, e.getEstimatedT60());
        tot += sOut - sIn; ++cnt; totL += lsdIn - lsdOut; totT += tail;
    }
    std::printf ("MEAN  SDR gain %+.2f dB | LSD gain %+.2f dB | tail %.1f dB\n", tot / cnt, totL / cnt, totT / cnt);
}
