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

    int  getLatencySamples() const noexcept { return fftSize; }
    int  getFftSize() const noexcept        { return fftSize; }

    /** Called from the audio thread before process(). */
    void setParams (const EngineParams& p) noexcept { params = p; }

    /** In-place processing. numChannels <= maxChannels given to prepare(). */
    void process (float* const* channels, int numChannels, int numSamples) noexcept;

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
    void processFrame (int numChannels) noexcept;
    void computeGains (AnalysisState& st, const float* power) noexcept;
    void updateDecayTracker (AnalysisState& st, const float* power) noexcept;
    void updateBinMaps() noexcept;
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

    std::vector<std::vector<float>> inFifo, outFifo; // per channel, size fftSize
    int fifoPos = 0, hopCounter = 0;

    std::vector<std::vector<float>> spec;          // per channel, 2*fftSize (JUCE real FFT layout)
    std::vector<std::vector<float>> chanPow;       // per channel power
    std::vector<float> linkedPow, outPowAcc;

    std::array<AnalysisState, 2> states;

    // per-bin maps
    std::vector<int>   binBand;                    // user band index
    std::vector<float> binStrength;                // interpolated strength
    std::vector<float> binPresence;                // presence weighting
    std::vector<int>   binDecayBand;               // decay band index (lower)
    std::vector<float> binDecayFrac;               // interpolation fraction
    std::array<float, kNumDecayBands> decayBandCentres {};
    std::array<int, kNumDecayBands + 1> decayBandEdges {};

    // metering
    std::array<float, kNumDisplayBins> displayFreqs {};
    std::array<int,   kNumDisplayBins> displayBinLo {}, displayBinHi {};
    std::atomic<float> meterT60 { 0.8f }, meterReductionDb { 0.0f };
    float reductionSmooth = 0.0f;
};

} // namespace alpha
