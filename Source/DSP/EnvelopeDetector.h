#pragma once

#include <algorithm>
#include <cmath>

/**
 * 1176-style dual-stage envelope detector with program-dependent release.
 *
 * Two parallel one-pole followers (fast + slow) model the dual-capacitor
 * release circuit of the original hardware. Short transients release quickly
 * via the fast stage; sustained signals hold longer via the slow stage.
 * Output is max(fast, slow) — this is what makes the release program-dependent.
 *
 * Knob setters are reverse-mapped (1176 convention): 0 = slowest, 1 = fastest.
 * No JUCE dependency. No dynamic allocation. Real-time safe.
 */
class EnvelopeDetector
{
public:
    static constexpr float kAttackMinUs  =   20.0f;   // fastest attack  (µs)
    static constexpr float kAttackMaxUs  =  800.0f;   // slowest attack  (µs)
    static constexpr float kReleaseMinMs =   50.0f;   // fastest release (ms)
    static constexpr float kReleaseMaxMs = 1100.0f;   // slowest release (ms)

    EnvelopeDetector() = default;

    void prepare (double sampleRate);
    void reset();

    /** 1176-style reverse-mapped knobs: 0 = slowest, 1 = fastest.
        Exponential taper for musical response across the range. */
    void setAttackKnob  (float normalised);
    void setReleaseKnob (float normalised);

    /** Direct time setters (clamped to hardware range, no reverse mapping). */
    void setAttackUs  (float microseconds);
    void setReleaseMs (float milliseconds);

    /** Process one sample. Rectification is internal (abs). */
    float process (float input);

    float getEnvelope()  const { return std::max (envFast_, envSlow_); }
    float getAttackUs()  const { return attackUs_; }
    float getReleaseMs() const { return releaseMs_; }

private:
    void updateAttackCoeff();
    void updateReleaseCoeffs();

    double sampleRate_ = 44100.0;

    float attackUs_  = kAttackMaxUs;
    float releaseMs_ = kReleaseMaxMs;

    float attackCoeff_      = 0.0f;
    float releaseFastCoeff_ = 0.0f;
    float releaseSlowCoeff_ = 0.0f;

    float envFast_ = 0.0f;
    float envSlow_ = 0.0f;

    // Slow stage release is this factor × the knob release time,
    // modelling the larger capacitor in the 1176 detector circuit.
    static constexpr float kSlowReleaseFactor = 5.0f;
};
