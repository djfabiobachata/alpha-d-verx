/*
  ==============================================================================
    ALPHA D-VERX — Spectral de-reverberation engine

    Real-time late-reverberation suppressor working in the STFT domain.

    Signal model (Lebart / Habets statistical room model):
        the late reverberant power at frame n is predicted from the signal power
        Ne frames earlier, attenuated by the room's exponential energy decay:

            lambda_late(k, n) = exp(-2 * delta(k) * Ne * hop) * S(k, n - Ne)
            delta(k)          = 3 ln(10) / (T60(k) * fs)

    T60 is either set manually or estimated blindly per frequency band by
    tracking free-decay slopes after speech/vocal offsets.

    The suppression gain is a decision-directed Wiener gain computed per bin,
    shaped by six user bands (0..200 % strength, solo / delta / bypass),
    an early-reflection boundary, tail smoothing and a presence restorer.
  ==============================================================================
*/

#pragma once
#include <limits>

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

namespace alpha
{

static constexpr int kNumBands       = 6;
static constexpr int kNumCrossovers  = kNumBands - 1;
static constexpr int kNumDisplayBins = 160;
static constexpr int kNumDecayBands  = 8;

/** Internal tuning constants (exposed so the offline benchmark can explore them). */
struct EngineTuning
{
    float kappaMin      = 0.55f;   // DRR weighting at EARLY = 0   (close-mic friendly)
    float kappaMax      = 1.00f;   // DRR weighting at EARLY = 100 (classic Lebart model)
    float overSub       = 1.6f;
    float onsetRatio    = 2.0f;    // power rise vs. recent average that marks direct sound
    float onsetFloor    = 0.55f;   // minimum gain on detected onsets
    float mnThreshold   = 0.40f;   // musical-noise post-filter: frame SRR threshold
    float mnWidth       = 10.0f;   // musical-noise post-filter: max half-width (bins @ 48k/2048)
    float percentile    = 0.30f;   // T60 tracker percentile
    float decayWindow   = 0.15f;   // seconds of free decay analysed per estimate
    float minPriori     = 0.0032f; // minimum a-priori SRR (~ -25 dB)
    float alphaDialog   = 0.93f;   // decision-directed smoothing (dialogue)
    float alphaVocal    = 0.965f;  // decision-directed smoothing (vocal)
    float offsetZeta    = 0.35f;   // frame SRR below which the release becomes fast (voice offset)
    float fastRelease   = 0.006f;  // seconds
    bool  useOffsetRelease = true;
    float berouti       = 2.0f;    // extra over-subtraction applied where the bin is reverb-dominated
    float attackSec     = 0.030f;  // gain attack for non-onset bins (onsets open instantly)
    int   gainLaw       = 0;       // 0 = decision-directed Wiener, 1 = smoothed power subtraction, 2 = blend
    bool  useRecursive  = true;
    bool  useOnset      = true;
    bool  useMusicalNoise = true;
};

EngineTuning& engineTuning() noexcept;

struct EngineParams
{
    float amount = 0.8f;                         // 0..1   main de-reverb amount
    std::array<float, kNumBands> bandStrength { 1, 1, 1, 1, 1, 1 }; // 0..2
    std::array<bool,  kNumBands> bandSolo   {};
    std::array<bool,  kNumBands> bandDelta  {};
    std::array<bool,  kNumBands> bandBypass {};
    std::array<float, kNumCrossovers> crossover { 150.0f, 500.0f, 1500.0f, 4000.0f, 9000.0f };
    float tail      = 0.35f;                     // 0..1   tail smoothing
    float early     = 0.40f;                     // 0..1   early-reflection reach
    float presence  = 0.25f;                     // 0..1   presence restore
    bool  vocalMode = false;                     // false = dialogue, true = sung vocal
    bool  autoDecay = true;
    float manualT60 = 0.8f;                      // seconds
    bool  stereoLink = true;
    int   monitor    = 0;                        // 0 = voice (output), 1 = removed reverb (delta)
};

class DereverbEngine
{
public:
    DereverbEngine();

    void prepare (double sampleRate, int maxChannels);
    void reset();

    /** One FFT frame plus one hop: the extra hop lets each frame's work be spread
        evenly over the following audio blocks instead of landing in a single one. */
    int  getLatencySamples() const noexcept { return fftSize + hop; }
    int  getFftSize() const noexcept        { return fftSize; }

    /** Called from the audio thread before process(). */
    void setParams (const EngineParams& p) noexcept { params = p; }

    /** In-place processing. numChannels <= maxChannels given to prepare(). */
    void process (float* const* channels, int numChannels, int numSamples) noexcept;

    /** How many times the engine had to recover from a NaN / Inf (tests, diagnostics). */
    int getRecoveries() const noexcept { return recoveries; }

    /** Tests only: a NaN in the reverb estimate, as a numerical accident would leave. */
    void debugPoisonForTests() noexcept
    {
        for (auto& st : states)
            std::fill (st.revRec.begin(), st.revRec.end(), std::numeric_limits<float>::quiet_NaN());
    }

    //==========================================================================
    // Metering (written by audio thread, read by GUI thread)
    float getEstimatedT60() const noexcept   { return meterT60.load (std::memory_order_relaxed); }
    float getReductionDb() const noexcept    { return meterReductionDb.load (std::memory_order_relaxed); }
    float getDisplayFrequency (int i) const noexcept { return displayFreqs[(size_t) i]; }

    std::array<std::atomic<float>, kNumDisplayBins> displayIn, displayOut, displayReverb;

private:
    struct AnalysisState
    {
        std::vector<float> smoothPow;          // S(k,n)
        std::vector<float> prevSmooth;         // S(k,n-1)
        std::vector<float> revRec;             // recursive reverberant PSD (stage 1)
        std::vector<float> scratch;            // gain smoothing workspace
        std::vector<unsigned char> onset;      // bins flagged as direct-sound onsets this frame
        std::vector<std::vector<float>> hist;  // ring of S(k, n-i)
        int histPos = 0;
        std::vector<float> prevWiener;         // G(k, n-1)
        std::vector<float> prevPow;            // P(k, n-1)
        std::vector<float> smoothedGain;       // tail-smoothed gain
        std::vector<float> gainCore;           // suppression gain (<= 1)
        std::vector<float> gainOut;            // final gain incl. presence
        std::vector<float> lambda;             // late reverb PSD estimate

        // blind decay tracker
        std::array<std::vector<float>, kNumDecayBands> bandHistDb;
        std::array<int, kNumDecayBands> bandHistPos {};
        std::array<std::vector<float>, kNumDecayBands> t60Estimates;
        std::array<int, kNumDecayBands> t60EstPos {}, t60EstCount {}, cooldown {};
        std::array<float, kNumDecayBands> bandFloorDb {};
        std::array<float, kNumDecayBands> bandT60 {};
    };

    void allocate();
    void beginFrame (int numChannels) noexcept;
    void runStage (int stage) noexcept;
    void analyseChannel (int ch) noexcept;
    void gainStage (int index) noexcept;
    void synthesiseChannel (int ch) noexcept;
    void computeGains (AnalysisState& st, const float* power) noexcept;
    void updateDecayTracker (AnalysisState& st, const float* power) noexcept;
    void updateBinMaps() noexcept;
    bool binMapsNeedUpdate() const noexcept;
    void updateMeters (const float* inPow, const float* outPow, const float* lambda) noexcept;

    float binFrequency (int k) const noexcept { return (float) k * (float) sampleRate / (float) fftSize; }

    //==========================================================================
    EngineParams params;
    double sampleRate = 48000.0;
    int maxCh = 2;
    int fftOrder = 11, fftSize = 2048, hop = 512, numBins = 1025;
    int histDepth = 16;

    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window;                     // sqrt-Hann

    std::vector<std::vector<float>> inFifo;          // per channel, size fftSize (input history)
    std::vector<std::vector<float>> outFifo;         // per channel, size fftSize + hop (overlap-add)
    std::vector<std::vector<float>> frameIn;         // per channel snapshot of the frame being processed
    int fifoPos = 0, readPos = 0, hopCounter = 0, outLen = 2560;

    // staged frame processing (work spread over the hop following each frame)
    int frameChannels = 0, frameOutPos = 0;
    bool frameLinked = true;
    int stagesTotal = 0, stagesDone = 0;

    std::vector<std::vector<float>> spec;          // per channel, 2*fftSize (JUCE real FFT layout)
    std::vector<std::vector<float>> chanPow;       // per channel power
    std::vector<float> linkedPow, outPowAcc;

    std::array<AnalysisState, 2> states;
    int recoveries = 0;
    bool statesFinite() const noexcept;

    // per-bin maps
    std::vector<int>   binBand;                    // user band index
    std::vector<float> binStrength;                // interpolated strength
    std::vector<float> binPresence;                // presence weighting
    std::vector<int>   binDecayBand;               // decay band index (lower)
    std::vector<float> binDecayFrac;               // interpolation fraction
    std::array<float, kNumDecayBands> decayBandCentres {};

    // inputs the per-bin maps were last built from (rebuilt only when these change)
    bool  mapsValid = false;
    bool  mapsVocal = false;
    std::array<float, kNumBands> mapsStrength {};
    std::array<float, kNumCrossovers> mapsCrossover {};
    std::array<int, kNumDecayBands + 1> decayBandEdges {};

    // metering
    std::array<float, kNumDisplayBins> displayFreqs {};
    std::array<int,   kNumDisplayBins> displayBinLo {}, displayBinHi {};
    std::atomic<float> meterT60 { 0.8f }, meterReductionDb { 0.0f };
    float reductionSmooth = 0.0f;
};

} // namespace alpha
