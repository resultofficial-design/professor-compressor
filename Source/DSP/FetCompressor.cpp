#include "FetCompressor.h"

#include <algorithm>
#include <cmath>

void FetCompressor::prepare (double sampleRate, int maxBlockSize)
{
    jassert (maxBlockSize <= kMaxBlockSize);
    (void) maxBlockSize;

    sampleRate_ = sampleRate;
    envelope_.prepare (sampleRate);
    reset();
}

void FetCompressor::reset()
{
    envelope_.reset();
    currentGainReductionDb_ = 0.0f;
}

void FetCompressor::setParameters (const Parameters& params)
{
    params_ = params;
    envelope_.setAttackMs (params.attackMs);
    envelope_.setReleaseMs (params.releaseMs);
}

//==============================================================================
float FetCompressor::computeGainReductionDb (float inputLevelDb) const
{
    const float threshold = params_.thresholdDb;
    const float ratio     = params_.ratio;
    const float halfKnee  = params_.kneeDb * 0.5f;

    float outputDb;

    if (inputLevelDb <= threshold - halfKnee)
    {
        // Below knee — no compression
        outputDb = inputLevelDb;
    }
    else if (inputLevelDb >= threshold + halfKnee)
    {
        // Above knee — full ratio compression
        outputDb = threshold + (inputLevelDb - threshold) / ratio;
    }
    else
    {
        // Inside the soft-knee region
        const float x = inputLevelDb - threshold + halfKnee;
        outputDb = inputLevelDb + ((1.0f / ratio) - 1.0f) * x * x / (2.0f * params_.kneeDb);
    }

    return outputDb - inputLevelDb; // always <= 0
}

//==============================================================================
void FetCompressor::process (juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels == 0 || numSamples == 0)
        return;

    jassert (numSamples <= kMaxBlockSize);

    // ---- Pre-compute constants ------------------------------------------------
    const float inputGain  = juce::Decibels::decibelsToGain (params_.inputGainDb);
    const float makeupGain = juce::Decibels::decibelsToGain (params_.makeupGainDb);
    const float wetMix     = params_.mix;
    const float dryMix     = 1.0f - wetMix;

    const float satDrive      = 1.0f + params_.saturation * 3.0f;
    const bool  applySat      = params_.saturation > 0.001f;
    const float satNorm       = applySat ? Waveshaper::normalizationGain (satDrive) : 1.0f;

    // ---- Apply input gain -----------------------------------------------------
    if (std::abs (params_.inputGainDb) > 0.01f)
        buffer.applyGain (inputGain);

    // ---- Compute per-sample gain (stereo-linked peak detection) ---------------
    float peakGr = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // Find the louder channel (absolute value)
        float level = std::abs (buffer.getSample (0, i));

        for (int ch = 1; ch < numChannels; ++ch)
            level = std::max (level, std::abs (buffer.getSample (ch, i)));

        // Smooth the level
        const float envLevel = envelope_.process (level);

        // Convert to dB
        const float envDb = (envLevel > 1e-6f)
                                ? 20.0f * std::log10 (envLevel)
                                : -120.0f;

        // Gain reduction in dB
        const float grDb = computeGainReductionDb (envDb);
        gainBuffer_[i]   = juce::Decibels::decibelsToGain (grDb);

        if (grDb < peakGr)
            peakGr = grDb;
    }

    currentGainReductionDb_ = peakGr;

    // ---- Apply gain reduction, saturation, makeup, and mix --------------------
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float dry = data[i];
            float wet = data[i] * gainBuffer_[i];

            if (applySat)
                wet = Waveshaper::fetSaturate (wet, satDrive) * satNorm;

            wet *= makeupGain;

            data[i] = dry * dryMix + wet * wetMix;
        }
    }
}
