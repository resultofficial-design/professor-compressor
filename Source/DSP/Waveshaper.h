#pragma once

#include <cmath>

/**
 * Static waveshaping utilities modelling FET nonlinearities.
 * Header-only, no JUCE dependency.
 */
class Waveshaper
{
public:
    /** Symmetric soft saturation (odd harmonics). */
    static float softSaturate (float input, float drive)
    {
        return std::tanh (input * drive);
    }

    /**
     * Asymmetric FET-style saturation.
     * The negative half-cycle is compressed slightly more than the positive,
     * introducing even-order harmonics characteristic of FET circuits.
     */
    static float fetSaturate (float input, float drive)
    {
        const float x = input * drive;

        if (x >= 0.0f)
            return std::tanh (x);

        // Softer negative swing produces 2nd-harmonic content
        return std::tanh (x * 0.85f) * (1.0f / 0.85f);
    }

    /** Returns a gain factor so that softSaturate(1.0, drive) maps to ~1.0. */
    static float normalizationGain (float drive)
    {
        return (drive > 0.001f) ? (1.0f / std::tanh (drive)) : 1.0f;
    }
};
