#pragma once

#include "EnvelopeDetector.h"
#include "Waveshaper.h"
#include <JuceHeader.h>

/**
 * Stereo-linked FET-style compressor with soft-knee gain reduction,
 * optional FET saturation, and dry/wet mix.
 *
 * Real-time safe: all buffers are fixed-size, no allocations in process().
 */
class FetCompressor
{
public:
    struct Parameters
    {
        float inputGainDb  =   0.0f;   // pre-compression gain
        float thresholdDb  = -10.0f;
        float ratio        =   4.0f;   // >= 1.0
        float attackMs     =   0.5f;
        float releaseMs    =  50.0f;
        float kneeDb       =   6.0f;   // 0 = hard knee
        float makeupGainDb =   0.0f;   // post-compression gain
        float mix          =   1.0f;   // 0 = dry, 1 = wet
        float saturation   =   0.0f;   // 0 = clean, 1 = full FET colour
    };

    FetCompressor() = default;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void setParameters (const Parameters& params);

    /** Process audio in-place. Supports mono or stereo (stereo-linked detection). */
    void process (juce::AudioBuffer<float>& buffer);

    /** Peak gain reduction in dB from the most recent process() call (always <= 0). */
    float getGainReductionDb() const { return currentGainReductionDb_; }

private:
    float computeGainReductionDb (float inputLevelDb) const;

    Parameters params_;
    EnvelopeDetector envelope_;

    double sampleRate_            = 44100.0;
    float  currentGainReductionDb_ = 0.0f;

    // Fixed-size work buffer — supports block sizes up to 8192 samples.
    static constexpr int kMaxBlockSize = 8192;
    float gainBuffer_[kMaxBlockSize] {};
};
