/*
  ==============================================================================
    ALPHA D-VERX — Spectral de-reverberation engine (implementation)
  ==============================================================================
*/

#include "DereverbEngine.h"
#include "AlphaSafety.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace alpha
{

namespace
{
    constexpr float kEps        = 1.0e-20f;
    constexpr float kGainFloor  = 0.01f;    // -40 dB absolute floor

    inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
    inline float toDb (float p) noexcept                    { return 10.0f * std::log10 (p + kEps); }

    /** log2 approximation (max error ~0.005, i.e. ~0.015 dB) - far cheaper than std::log2. */
    inline float fastLog2 (float x) noexcept
    {
        std::uint32_t bits;
        std::memcpy (&bits, &x, sizeof (bits));
        const float e = (float) (int) ((bits >> 23) & 255u) - 128.0f;
        bits = (bits & ~(255u << 23)) | (127u << 23);
        float m;
        std::memcpy (&m, &bits, sizeof (m));
        return e + (-0.34484843f * m + 2.02466578f) * m - 0.67487759f;
    }

    constexpr float kDbPerLog2 = 3.0102999566f;   // 10*log10(2)
}

EngineTuning& engineTuning() noexcept
{
    static EngineTuning t;
    return t;
}

DereverbEngine::DereverbEngine()
{
    for (int i = 0; i < kNumDisplayBins; ++i)
    {
        displayIn[(size_t) i].store (-120.0f);
        displayOut[(size_t) i].store (-120.0f);
        displayReverb[(size_t) i].store (-120.0f);
    }
}

void DereverbEngine::prepare (double sr, int maxChannels)
{
    sampleRate = sr > 0.0 ? sr : 48000.0;
    maxCh      = juce::jlimit (1, 2, maxChannels);

    // keep the analysis frame at ~43 ms regardless of sample rate
    if      (sampleRate <= 50000.0)  fftOrder = 11;
    else if (sampleRate <= 100000.0) fftOrder = 12;
    else                             fftOrder = 13;

    fftSize = 1 << fftOrder;
    hop     = fftSize / 4;
    numBins = fftSize / 2 + 1;

    allocate();
    reset();
}

void DereverbEngine::allocate()
{
    mapsValid = false;
    fft = std::make_unique<juce::dsp::FFT> (fftOrder);

    // periodic sqrt-Hann: analysis * synthesis = Hann, which sums to 2 at 75 % overlap
    window.assign ((size_t) fftSize, 0.0f);
    for (int i = 0; i < fftSize; ++i)
        window[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) fftSize));

    inFifo.assign  ((size_t) maxCh, std::vector<float> ((size_t) fftSize, 0.0f));
    outLen = fftSize + hop;
    outFifo.assign ((size_t) maxCh, std::vector<float> ((size_t) outLen, 0.0f));
    frameIn.assign ((size_t) maxCh, std::vector<float> ((size_t) fftSize, 0.0f));
    spec.assign    ((size_t) maxCh, std::vector<float> ((size_t) fftSize * 2, 0.0f));
    chanPow.assign ((size_t) maxCh, std::vector<float> ((size_t) numBins, 0.0f));
    linkedPow.assign ((size_t) numBins, 0.0f);
    outPowAcc.assign ((size_t) numBins, 0.0f);

    const float hopSec = (float) hop / (float) sampleRate;
    histDepth = juce::jmax (4, (int) std::ceil (0.12f / hopSec) + 2);
    const int decayWin = juce::jlimit (5, 64, (int) std::round (engineTuning().decayWindow / hopSec));

    for (auto& st : states)
    {
        st.smoothPow.assign ((size_t) numBins, 0.0f);
        st.prevSmooth.assign ((size_t) numBins, 0.0f);
        st.revRec.assign ((size_t) numBins, 0.0f);
        st.scratch.assign ((size_t) numBins + 1, 0.0f);
        st.onset.assign ((size_t) numBins, 0);
        st.hist.assign ((size_t) histDepth, std::vector<float> ((size_t) numBins, 0.0f));
        st.prevWiener.assign ((size_t) numBins, 1.0f);
        st.prevPow.assign ((size_t) numBins, 0.0f);
        st.smoothedGain.assign ((size_t) numBins, 1.0f);
        st.gainCore.assign ((size_t) numBins, 1.0f);
        st.gainOut.assign ((size_t) numBins, 1.0f);
        st.lambda.assign ((size_t) numBins, 0.0f);

        for (int b = 0; b < kNumDecayBands; ++b)
        {
            st.bandHistDb[(size_t) b].assign ((size_t) decayWin, -120.0f);
            st.t60Estimates[(size_t) b].assign (48, 0.0f);
        }
    }

    binBand.assign ((size_t) numBins, 0);
    binStrength.assign ((size_t) numBins, 1.0f);
    binPresence.assign ((size_t) numBins, 0.0f);
    binDecayBand.assign ((size_t) numBins, 0);
    binDecayFrac.assign ((size_t) numBins, 0.0f);

    // decay-tracker bands: octaves centred 125 Hz .. 16 kHz
    const float nyq = (float) sampleRate * 0.5f;
    for (int b = 0; b < kNumDecayBands; ++b)
        decayBandCentres[(size_t) b] = 125.0f * std::pow (2.0f, (float) b);

    for (int b = 0; b <= kNumDecayBands; ++b)
    {
        const float edgeHz = juce::jmin (nyq, 125.0f * std::pow (2.0f, (float) b - 0.5f));
        decayBandEdges[(size_t) b] = juce::jlimit (1, numBins - 1, (int) std::round (edgeHz * (float) fftSize / (float) sampleRate));
    }
    decayBandEdges[(size_t) kNumDecayBands] = numBins - 1;

    for (int k = 0; k < numBins; ++k)
    {
        const float f   = juce::jmax (1.0f, binFrequency (k));
        const float pos = juce::jlimit (0.0f, (float) (kNumDecayBands - 1), std::log2 (f / 125.0f));
        const int lo    = juce::jmin ((int) pos, kNumDecayBands - 2);
        binDecayBand[(size_t) k] = lo;
        binDecayFrac[(size_t) k] = pos - (float) lo;
    }

    // display mapping: log-spaced 20 Hz .. 20 kHz
    for (int i = 0; i < kNumDisplayBins; ++i)
    {
        const float t  = (float) i / (float) (kNumDisplayBins - 1);
        const float f0 = 20.0f * std::pow (1000.0f, t - 0.5f / (float) kNumDisplayBins);
        const float f1 = 20.0f * std::pow (1000.0f, t + 0.5f / (float) kNumDisplayBins);
        displayFreqs[(size_t) i] = 20.0f * std::pow (1000.0f, t);
        int lo = (int) std::floor (f0 * (float) fftSize / (float) sampleRate);
        int hi = (int) std::ceil  (f1 * (float) fftSize / (float) sampleRate);
        lo = juce::jlimit (1, numBins - 1, lo);
        hi = juce::jlimit (lo, numBins - 1, hi);
        displayBinLo[(size_t) i] = lo;
        displayBinHi[(size_t) i] = hi;
    }
}

void DereverbEngine::reset()
{
    for (auto& v : inFifo)  std::fill (v.begin(), v.end(), 0.0f);
    for (auto& v : outFifo) std::fill (v.begin(), v.end(), 0.0f);
    for (auto& v : frameIn) std::fill (v.begin(), v.end(), 0.0f);
    fifoPos = 0;
    readPos = 0;
    hopCounter = 0;
    stagesTotal = 0;
    stagesDone = 0;
    frameChannels = 0;

    for (auto& st : states)
    {
        std::fill (st.smoothPow.begin(), st.smoothPow.end(), 0.0f);
        std::fill (st.prevSmooth.begin(), st.prevSmooth.end(), 0.0f);
        std::fill (st.revRec.begin(), st.revRec.end(), 0.0f);
        for (auto& h : st.hist) std::fill (h.begin(), h.end(), 0.0f);
        st.histPos = 0;
        std::fill (st.prevWiener.begin(), st.prevWiener.end(), 1.0f);
        std::fill (st.prevPow.begin(), st.prevPow.end(), 0.0f);
        std::fill (st.smoothedGain.begin(), st.smoothedGain.end(), 1.0f);
        std::fill (st.gainCore.begin(), st.gainCore.end(), 1.0f);
        std::fill (st.gainOut.begin(), st.gainOut.end(), 1.0f);
        std::fill (st.lambda.begin(), st.lambda.end(), 0.0f);

        for (int b = 0; b < kNumDecayBands; ++b)
        {
            std::fill (st.bandHistDb[(size_t) b].begin(), st.bandHistDb[(size_t) b].end(), -120.0f);
            st.bandHistPos[(size_t) b] = 0;
            st.t60EstPos[(size_t) b] = 0;
            st.t60EstCount[(size_t) b] = 0;
            st.cooldown[(size_t) b] = 0;
            st.bandFloorDb[(size_t) b] = -100.0f;
            st.bandT60[(size_t) b] = 0.7f;
        }
    }

    reductionSmooth = 0.0f;
    meterReductionDb.store (0.0f);
}

//==============================================================================
void DereverbEngine::process (float* const* channels, int numChannels, int numSamples) noexcept
{
    numChannels = juce::jmin (numChannels, maxCh);
    if (numChannels <= 0 || numSamples <= 0 || fft == nullptr)
        return;

    int done = 0;
    while (done < numSamples)
    {
        const int n = juce::jmin (numSamples - done, hop - hopCounter);

        for (int ch = 0; ch < maxCh; ++ch)
        {
            float* out = outFifo[(size_t) ch].data();
            int q = readPos;

            if (ch < numChannels)
            {
                float* io = channels[ch] + done;
                float* in = inFifo[(size_t) ch].data();
                int p = fifoPos;

                for (int i = 0; i < n; ++i)
                {
                    const float x = alpha_safety::sanitize (io[i]);   // NaN, Inf, absurd values -> 0
                    in[p]  = x;
                    io[i]  = out[q];
                    out[q] = 0.0f;
                    if (++p == fftSize) p = 0;
                    if (++q == outLen)  q = 0;
                }
            }
            else
            {
                // channel not supplied in this block: keep its output FIFO consumed
                for (int i = 0; i < n; ++i)
                {
                    out[q] = 0.0f;
                    if (++q == outLen) q = 0;
                }
            }
        }

        fifoPos     = (fifoPos + n) % fftSize;
        readPos     = (readPos + n) % outLen;
        hopCounter += n;
        done       += n;

        // run the pending frame's stages in proportion to how far through the hop we are,
        // so that with small host buffers each block only carries a slice of the work
        const int due = hopCounter >= hop ? stagesTotal : (stagesTotal * hopCounter) / hop;
        while (stagesDone < due)
            runStage (stagesDone++);

        if (hopCounter >= hop)
        {
            hopCounter = 0;
            beginFrame (numChannels);
        }
    }

    // self-healing: a NaN / Inf in the spectral states (reverb estimate, smoothed power, gains,
    // decay times) would feed itself forever. Some of it becomes NaN at the output, some of it is
    // hidden by max()/min() as "maximum suppression": either way the plug-in only recovered when
    // it was re-inserted. Check both and reset.
    if (! alpha_safety::isClean (channels, numChannels, numSamples) || ! statesFinite())
    {
        for (int ch = 0; ch < numChannels; ++ch)
            std::fill (channels[ch], channels[ch] + numSamples, 0.0f);
        reset();
        ++recoveries;
    }
}

bool DereverbEngine::statesFinite() const noexcept
{
    auto finite = [] (const std::vector<float>& v)
    {
        for (const float x : v)
            if (! alpha_safety::isFinite (x))
                return false;
        return true;
    };
    for (const auto& st : states)
    {
        if (! finite (st.smoothPow) || ! finite (st.revRec) || ! finite (st.prevWiener) || ! finite (st.prevPow)
            || ! finite (st.smoothedGain) || ! finite (st.lambda))
            return false;
        for (const float t : st.bandT60)
            if (! alpha_safety::isFinite (t))
                return false;
    }
    return true;
}

//==============================================================================
bool DereverbEngine::binMapsNeedUpdate() const noexcept
{
    return ! mapsValid
        || mapsVocal != params.vocalMode
        || mapsStrength != params.bandStrength
        || mapsCrossover != params.crossover;
}

void DereverbEngine::updateBinMaps() noexcept
{
    mapsValid     = true;
    mapsVocal     = params.vocalMode;
    mapsStrength  = params.bandStrength;
    mapsCrossover = params.crossover;

    // per-bin strength, interpolated smoothly across crossovers (+-1/6 octave)
    std::array<float, kNumCrossovers> xo = params.crossover;
    for (int i = 1; i < kNumCrossovers; ++i)
        xo[(size_t) i] = juce::jmax (xo[(size_t) i], xo[(size_t) i - 1] * 1.05f);

    const float presCentre = params.vocalMode ? 5000.0f : 3800.0f;
    constexpr float halfWidthOct = 1.0f / 6.0f;

    for (int k = 0; k < numBins; ++k)
    {
        const float f  = juce::jmax (1.0f, binFrequency (k));
        const float lf = std::log2 (f);

        int band = 0;
        while (band < kNumCrossovers && f >= xo[(size_t) band])
            ++band;
        binBand[(size_t) k] = band;

        float s = params.bandStrength[(size_t) band];

        // blend with neighbour near the crossover to avoid hard spectral edges
        if (band > 0)
        {
            const float d = lf - std::log2 (xo[(size_t) band - 1]);
            if (d < halfWidthOct)
            {
                const float t = 0.5f + 0.5f * d / halfWidthOct;
                s = lerp (params.bandStrength[(size_t) band - 1], s, t);
            }
        }
        if (band < kNumCrossovers)
        {
            const float d = std::log2 (xo[(size_t) band]) - lf;
            if (d < halfWidthOct)
            {
                const float t = 0.5f + 0.5f * d / halfWidthOct;
                s = lerp (params.bandStrength[(size_t) band + 1], s, t);
            }
        }
        binStrength[(size_t) k] = s;

        const float po = std::log2 (f / presCentre);
        binPresence[(size_t) k] = std::exp (-0.5f * po * po / (0.9f * 0.9f));
    }
}

//==============================================================================
void DereverbEngine::updateDecayTracker (AnalysisState& st, const float* power) noexcept
{
    const float hopSec = (float) hop / (float) sampleRate;
    const float smoothCoef = 1.0f - std::exp (-hopSec / 1.5f);

    for (int b = 0; b < kNumDecayBands; ++b)
    {
        const int k0 = decayBandEdges[(size_t) b];
        const int k1 = decayBandEdges[(size_t) b + 1];
        if (k1 <= k0)
            continue;

        double sum = 0.0;
        for (int k = k0; k < k1; ++k)
            sum += power[k];

        const float e = toDb ((float) (sum / (double) (k1 - k0)));

        auto& ring = st.bandHistDb[(size_t) b];
        const int M = (int) ring.size();
        int& pos = st.bandHistPos[(size_t) b];
        ring[(size_t) pos] = e;
        pos = (pos + 1) % M;

        // noise-floor tracker: instant fall, slow rise (~3 dB/s)
        float& floorDb = st.bandFloorDb[(size_t) b];
        floorDb = (e < floorDb) ? e : floorDb + 3.0f * hopSec;

        if (st.cooldown[(size_t) b] > 0)
        {
            --st.cooldown[(size_t) b];
        }
        else
        {
            // ordered copy oldest -> newest
            std::array<float, 64> v {};
            const int m = juce::jmin (M, 64);
            for (int i = 0; i < m; ++i)
                v[(size_t) i] = ring[(size_t) ((pos + i) % M)];

            bool monotonic = true;
            for (int i = 1; i < m && monotonic; ++i)
                monotonic = v[(size_t) i] <= v[(size_t) i - 1] + 0.5f;

            const float drop = v[0] - v[(size_t) m - 1];

            if (monotonic && drop >= 4.0f
                && v[0] > floorDb + 25.0f
                && v[(size_t) m - 1] > floorDb + 8.0f)
            {
                // least-squares slope + linearity check
                const float xm = 0.5f * (float) (m - 1);
                float ym = 0.0f;
                for (int i = 0; i < m; ++i) ym += v[(size_t) i];
                ym /= (float) m;

                float sxy = 0.0f, sxx = 0.0f;
                for (int i = 0; i < m; ++i)
                {
                    const float dx = (float) i - xm;
                    sxy += dx * (v[(size_t) i] - ym);
                    sxx += dx * dx;
                }
                const float slope = sxy / juce::jmax (sxx, 1.0e-6f);     // dB per frame

                float res = 0.0f;
                for (int i = 0; i < m; ++i)
                {
                    const float r = v[(size_t) i] - (ym + slope * ((float) i - xm));
                    res += r * r;
                }
                res = std::sqrt (res / (float) m);

                if (slope < -0.01f && res < 1.2f)
                {
                    const float t60 = (-60.0f / slope) * hopSec;
                    if (t60 > 0.08f && t60 < 6.0f)
                    {
                        auto& est = st.t60Estimates[(size_t) b];
                        est[(size_t) st.t60EstPos[(size_t) b]] = t60;
                        st.t60EstPos[(size_t) b] = (st.t60EstPos[(size_t) b] + 1) % (int) est.size();
                        st.t60EstCount[(size_t) b] = juce::jmin (st.t60EstCount[(size_t) b] + 1, (int) est.size());
                        st.cooldown[(size_t) b] = M / 2;
                    }
                }
            }
        }

        // target = 30th percentile of collected decay estimates (offsets bias long, so stay low)
        const int cnt = st.t60EstCount[(size_t) b];
        if (cnt >= 4)
        {
            std::array<float, 48> tmp {};
            for (int i = 0; i < cnt; ++i)
                tmp[(size_t) i] = st.t60Estimates[(size_t) b][(size_t) i];

            const int nth = juce::jlimit (0, cnt - 1, (int) std::floor (engineTuning().percentile * (float) cnt));
            std::nth_element (tmp.begin(), tmp.begin() + nth, tmp.begin() + cnt);
            st.bandT60[(size_t) b] += (tmp[(size_t) nth] - st.bandT60[(size_t) b]) * smoothCoef;
        }
    }
}

//==============================================================================
void DereverbEngine::computeGains (AnalysisState& st, const float* power) noexcept
{
    const float fs     = (float) sampleRate;
    const float hopSec = (float) hop / fs;
    const bool  vocal  = params.vocalMode;

    if (params.autoDecay)
        updateDecayTracker (st, power);

    // ---- per-band T60 -> global (median of valid bands) --------------------
    std::array<float, kNumDecayBands> t60b {};
    {
        std::array<float, kNumDecayBands> sorted {};
        int n = 0;
        for (int b = 0; b < kNumDecayBands; ++b)
            if (decayBandEdges[(size_t) b + 1] > decayBandEdges[(size_t) b])
                sorted[(size_t) n++] = st.bandT60[(size_t) b];

        float globalT60 = 0.7f;
        if (n > 0)
        {
            std::nth_element (sorted.begin(), sorted.begin() + n / 2, sorted.begin() + n);
            globalT60 = sorted[(size_t) n / 2];
        }

        for (int b = 0; b < kNumDecayBands; ++b)
            t60b[(size_t) b] = params.autoDecay ? juce::jlimit (0.1f, 5.0f, 0.5f * st.bandT60[(size_t) b] + 0.5f * globalT60)
                                                : juce::jlimit (0.1f, 8.0f, params.manualT60);

        if (&st == &states[0])
            meterT60.store (params.autoDecay ? globalT60 : params.manualT60, std::memory_order_relaxed);
    }

    const auto& tun = engineTuning();

    // ---- early / late boundary --------------------------------------------
    const float tBoundary = lerp (0.080f, 0.020f, params.early) + (vocal ? 0.012f : 0.0f);
    const int   Ne        = juce::jlimit (1, histDepth - 1, (int) std::round (tBoundary / hopSec));

    // DRR weighting of the reverberant model (Habets' generalised model):
    // kappa < 1 assumes a stronger direct path (close microphone) and avoids eating the voice.
    const float kappa = tun.useRecursive ? lerp (tun.kappaMin, tun.kappaMax, params.early) : 1.0f;

    // ---- stage 1: smoothed power + recursive reverberant PSD ---------------
    const float aS = std::exp (-hopSec / 0.015f);
    for (int k = 0; k < numBins; ++k)
    {
        st.prevSmooth[(size_t) k] = st.smoothPow[(size_t) k];
        st.smoothPow[(size_t) k]  = aS * st.smoothPow[(size_t) k] + (1.0f - aS) * power[k];
    }

    const int   lag  = tun.useRecursive ? juce::jmax (0, Ne - 1) : Ne;
    const float tLag = (float) lag * hopSec;

    // energy-decay factors per octave band (16 pow() per frame instead of 2 per bin),
    // interpolated per bin below
    std::array<float, kNumDecayBands> a1Band {}, lagBand {};
    for (int b = 0; b < kNumDecayBands; ++b)
    {
        a1Band[(size_t) b]  = std::pow (10.0f, -6.0f * hopSec / t60b[(size_t) b]);   // per hop
        lagBand[(size_t) b] = std::pow (10.0f, -6.0f * tLag   / t60b[(size_t) b]);   // over the early/late lag
    }

    auto bandLerp = [&] (const std::array<float, kNumDecayBands>& v, int k)
    {
        const int db = binDecayBand[(size_t) k];
        return lerp (v[(size_t) db], v[(size_t) db + 1], binDecayFrac[(size_t) k]);
    };

    auto& histNow = st.hist[(size_t) st.histPos];
    for (int k = 0; k < numBins; ++k)
    {
        if (tun.useRecursive)
        {
            const float a1 = bandLerp (a1Band, k);                                  // energy decay per hop
            float r = a1 * ((1.0f - kappa) * st.revRec[(size_t) k] + kappa * st.prevSmooth[(size_t) k]);
            r = juce::jmin (r, st.smoothPow[(size_t) k] * 1.25f);                   // reverb cannot exceed what we hear
            st.revRec[(size_t) k] = r;
            histNow[(size_t) k] = r;
        }
        else
        {
            histNow[(size_t) k] = st.smoothPow[(size_t) k];
        }
    }

    const auto& delayed = st.hist[(size_t) ((st.histPos - lag + histDepth) % histDepth)];
    st.histPos = (st.histPos + 1) % histDepth;

    // ---- gain law constants -----------------------------------------------
    const float alphaDD   = vocal ? tun.alphaVocal : tun.alphaDialog;
    const float modeOS    = vocal ? 0.85f : 1.0f;
    const float exponent  = params.amount;
    const float tail      = params.tail;
    const float releaseS  = 0.004f + tail * tail * 0.35f;
    float       aRel      = std::exp (-hopSec / releaseS);
    const float aAtt      = std::exp (-hopSec / juce::jmax (0.001f, tun.attackSec));
    const float presAmt   = params.presence * 0.55f;

    auto* G = st.gainCore.data();
    double frameNum = 0.0, frameDen = 0.0;
    const int kLow = juce::jmax (1, (int) std::round (100.0f * (float) fftSize / fs));

    // ---- stage 2: decision-directed Wiener gain + onset protection ---------
    for (int k = 0; k < numBins; ++k)
    {
        const float decay = bandLerp (lagBand, k);
        const float lam   = decay * delayed[(size_t) k];
        st.lambda[(size_t) k] = lam;

        const float P     = power[k];

        // Berouti-style SRR-dependent over-subtraction: bins whose recent energy is close to the
        // predicted reverb get suppressed harder, bins clearly carrying voice are left alone.
        const float srrDb = kDbPerLog2 * (fastLog2 (0.5f * P + 0.5f * st.smoothPow[(size_t) k] + kEps) - fastLog2 (lam + kEps));
        const float extra = 1.0f + tun.berouti * juce::jlimit (0.0f, 1.0f, (6.0f - srrDb) / 12.0f);

        const float beta = binStrength[(size_t) k] * modeOS * tun.overSub * extra;
        const float lamW = lam * beta + kEps;

        const float gamma = juce::jmin (P / lamW, 1.0e4f);
        const float prevG = st.prevWiener[(size_t) k];
        float xi = alphaDD * prevG * prevG * st.prevPow[(size_t) k] / lamW
                 + (1.0f - alphaDD) * juce::jmax (gamma - 1.0f, 0.0f);
        xi = juce::jmax (xi, tun.minPriori);

        float w = xi / (1.0f + xi);

        if (tun.gainLaw != 0)
        {
            // power subtraction on a lightly smoothed periodogram (less variance -> less musical noise)
            const float Ps = 0.5f * P + 0.5f * st.smoothPow[(size_t) k];
            const float ss = std::sqrt (juce::jmax (1.0f - lamW / (Ps + kEps), tun.minPriori));
            w = (tun.gainLaw == 1) ? ss : std::sqrt (w * ss);
        }

        // reverberation is smooth: a sudden rise of energy can only be direct sound
        if (tun.useOnset && beta > 0.0f)
        {
            const float rise = P / (tun.onsetRatio * st.prevSmooth[(size_t) k] + lam + kEps);
            st.onset[(size_t) k] = rise > 1.0f ? 1 : 0;
            if (rise > 1.0f)
                w = juce::jmax (w, juce::jmin (1.0f, tun.onsetFloor + 0.25f * std::log2 (rise)));
        }
        else
        {
            st.onset[(size_t) k] = 0;
        }

        st.prevWiener[(size_t) k] = w;
        st.prevPow[(size_t) k]    = P;

        G[k] = (beta <= 0.0f) ? 1.0f : w;

        if (k >= kLow)
        {
            frameNum += (double) (G[k] * P);
            frameDen += (double) P;
        }
    }

    // ---- musical-noise post-filter (Esch & Vary style) ---------------------
    // In frames that are mostly reverb, isolated surviving bins ("birdies") are
    // averaged with their neighbours; voiced frames keep full resolution.
    int halfWidth = 1;
    const float zeta = frameDen > 1.0e-12 ? (float) (frameNum / frameDen) : 0.0f;

    // offset-aware release: once the frame is dominated by reverb (voice has stopped)
    // the gain may fall quickly, so the loudest part of the tail is not let through;
    // while the voice is present the slow release keeps the sound smooth.
    if (tun.useOffsetRelease)
    {
        const float t = juce::jlimit (0.0f, 1.0f, zeta / tun.offsetZeta);
        const float rel = lerp (juce::jmin (tun.fastRelease, releaseS), releaseS, t * t);
        aRel = std::exp (-hopSec / rel);
    }

    if (tun.useMusicalNoise && frameDen > 1.0e-12)
    {
        if (zeta < tun.mnThreshold)
        {
            const float binScale = (float) fftSize / 2048.0f * 48000.0f / fs;
            halfWidth = juce::jmax (1, (int) std::round (tun.mnWidth * binScale * (1.0f - zeta / tun.mnThreshold)));
        }
    }

    {
        // moving average via prefix sums (tapered 3-tap when halfWidth == 1)
        auto& pre = st.scratch;
        pre[0] = 0.0f;
        for (int k = 0; k < numBins; ++k)
            pre[(size_t) k + 1] = pre[(size_t) k] + G[k];

        if (halfWidth <= 1)
        {
            float prev = G[0];
            for (int k = 1; k < numBins - 1; ++k)
            {
                const float cur = G[k];
                G[k] = 0.25f * prev + 0.5f * cur + 0.25f * G[k + 1];
                prev = cur;
            }
        }
        else
        {
            for (int k = 0; k < numBins; ++k)
            {
                const int a = juce::jmax (0, k - halfWidth), b = juce::jmin (numBins - 1, k + halfWidth);
                const float avg = (pre[(size_t) b + 1] - pre[(size_t) a]) / (float) (b - a + 1);
                G[k] = juce::jmin (G[k], avg);    // only pulls isolated peaks down
            }
        }
    }

    for (int k = 0; k < numBins; ++k)
    {
        const float gc = juce::jlimit (kGainFloor, 1.0f, G[k]);
        float g = exponent >= 0.999f ? gc
                : exponent <= 0.001f ? 1.0f
                : std::exp2 (exponent * fastLog2 (gc));
        g = juce::jmax (kGainFloor, g);

        if (params.bandBypass[(size_t) binBand[(size_t) k]])
            g = 1.0f;

        // tail smoothing: fast attack, programme-dependent release
        float& gs = st.smoothedGain[(size_t) k];
        if (g > gs)
            gs = st.onset[(size_t) k] ? g : aAtt * gs + (1.0f - aAtt) * g;
        else
            gs = aRel * gs + (1.0f - aRel) * g;

        G[k] = gs;
        st.gainOut[(size_t) k] = params.bandBypass[(size_t) binBand[(size_t) k]]
                                   ? 1.0f
                                   : gs * (1.0f + presAmt * binPresence[(size_t) k]);
    }
}

//==============================================================================
void DereverbEngine::beginFrame (int numChannels) noexcept
{
    frameChannels = numChannels;
    frameLinked   = params.stereoLink || numChannels == 1;

    // the frame's output belongs one hop later than the input frame end
    frameOutPos = (readPos + hop) % outLen;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const auto& in = inFifo[(size_t) ch];
        auto& dst = frameIn[(size_t) ch];
        const int first = fftSize - fifoPos;              // oldest sample is at fifoPos
        std::copy (in.begin() + fifoPos, in.end(), dst.begin());
        std::copy (in.begin(), in.begin() + fifoPos, dst.begin() + first);
    }

    stagesTotal = numChannels                            // forward FFTs
                + (frameLinked ? 1 : numChannels)        // gain computation
                + numChannels;                           // inverse FFTs + overlap-add
    stagesDone = 0;
}

void DereverbEngine::runStage (int stage) noexcept
{
    const int nCh = frameChannels;
    const int nGain = frameLinked ? 1 : nCh;

    if (stage < nCh)                 analyseChannel (stage);
    else if (stage < nCh + nGain)    gainStage (stage - nCh);
    else                             synthesiseChannel (stage - nCh - nGain);
}

void DereverbEngine::analyseChannel (int ch) noexcept
{
    auto* s = spec[(size_t) ch].data();
    const auto* in = frameIn[(size_t) ch].data();

    for (int j = 0; j < fftSize; ++j)
        s[j] = in[j] * window[(size_t) j];
    std::fill (s + fftSize, s + 2 * fftSize, 0.0f);

    fft->performRealOnlyForwardTransform (s, true);

    auto* pw = chanPow[(size_t) ch].data();
    for (int k = 0; k < numBins; ++k)
        pw[k] = s[2 * k] * s[2 * k] + s[2 * k + 1] * s[2 * k + 1];
}

void DereverbEngine::gainStage (int index) noexcept
{
    if (index == 0 && binMapsNeedUpdate())
        updateBinMaps();

    if (frameLinked)
    {
        const float scale = 1.0f / (float) frameChannels;
        for (int k = 0; k < numBins; ++k)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < frameChannels; ++ch)
                sum += chanPow[(size_t) ch][(size_t) k];
            linkedPow[(size_t) k] = sum * scale;
        }
        computeGains (states[0], linkedPow.data());
    }
    else
    {
        computeGains (states[(size_t) index], chanPow[(size_t) index].data());
    }
}

void DereverbEngine::synthesiseChannel (int ch) noexcept
{
    bool anySolo = false;
    for (auto so : params.bandSolo) anySolo = anySolo || so;

    const bool monitorDelta = params.monitor == 1;
    if (ch == 0)
        std::fill (outPowAcc.begin(), outPowAcc.end(), 0.0f);

    const auto& st = states[frameLinked ? 0 : (size_t) ch];
    auto* s = spec[(size_t) ch].data();

    for (int k = 0; k < numBins; ++k)
    {
        const int band = binBand[(size_t) k];
        float g;

        if (params.bandBypass[(size_t) band])
            g = monitorDelta ? 0.0f : 1.0f;
        else if (monitorDelta || params.bandDelta[(size_t) band])
            g = 1.0f - st.gainCore[(size_t) k];
        else
            g = st.gainOut[(size_t) k];

        if (anySolo && ! params.bandSolo[(size_t) band])
            g = 0.0f;

        s[2 * k]     *= g;
        s[2 * k + 1] *= g;
        outPowAcc[(size_t) k] += s[2 * k] * s[2 * k] + s[2 * k + 1] * s[2 * k + 1];
    }

    // zero the mirrored half before inverse (JUCE rebuilds it from the first half)
    std::fill (s + 2 * numBins, s + 2 * fftSize, 0.0f);
    fft->performRealOnlyInverseTransform (s);

    auto* out = outFifo[(size_t) ch].data();
    constexpr float olaScale = 0.5f;   // sum of Hann at 75 % overlap = 2
    const int first = juce::jmin (fftSize, outLen - frameOutPos);
    for (int j = 0; j < first; ++j)
        out[frameOutPos + j] += s[j] * window[(size_t) j] * olaScale;
    for (int j = first; j < fftSize; ++j)
        out[j - first] += s[j] * window[(size_t) j] * olaScale;

    if (ch == frameChannels - 1)
    {
        if (frameChannels > 1)
        {
            const float scale = 1.0f / (float) frameChannels;
            for (auto& v : outPowAcc) v *= scale;
        }
        const float* inPow = frameLinked ? linkedPow.data() : chanPow[0].data();
        updateMeters (inPow, outPowAcc.data(), states[0].lambda.data());
    }
}

void DereverbEngine::updateMeters (const float* inPow, const float* outPow, const float* lambda) noexcept
{
    // spectrum display (dB re. full-scale sine: |X|^2 of a full-scale sine with sqrt-Hann ~ (N/4)^2 * 0.5)
    const float ref = 1.0f / (0.125f * (float) fftSize * (float) fftSize * 0.25f);

    for (int i = 0; i < kNumDisplayBins; ++i)
    {
        float pi = 0.0f, po = 0.0f, pl = 0.0f;
        for (int k = displayBinLo[(size_t) i]; k <= displayBinHi[(size_t) i]; ++k)
        {
            pi = juce::jmax (pi, inPow[k]);
            po = juce::jmax (po, outPow[k]);
            pl = juce::jmax (pl, lambda[k]);
        }
        displayIn[(size_t) i].store (toDb (pi * ref), std::memory_order_relaxed);
        displayOut[(size_t) i].store (toDb (po * ref), std::memory_order_relaxed);
        displayReverb[(size_t) i].store (toDb (pl * ref), std::memory_order_relaxed);
    }

    double sIn = 0.0, sOut = 0.0;
    for (int k = 1; k < numBins; ++k)
    {
        sIn  += inPow[k];
        sOut += outPow[k];
    }

    float red = 0.0f;
    if (toDb ((float) sIn * ref) > -80.0f)
        red = juce::jlimit (-40.0f, 6.0f, toDb ((float) sOut) - toDb ((float) sIn));

    reductionSmooth += (red - reductionSmooth) * 0.35f;
    meterReductionDb.store (reductionSmooth, std::memory_order_relaxed);
}

} // namespace alpha
