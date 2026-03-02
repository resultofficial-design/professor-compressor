#include "EnvelopeDetector.h"

void EnvelopeDetector::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    updateAttackCoeff();
    updateReleaseCoeffs();
    reset();
}

void EnvelopeDetector::reset()
{
    envFast_ = 0.0f;
    envSlow_ = 0.0f;
}

//==============================================================================
// Reverse-mapped knobs: exponential taper from max (slow) down to min (fast).
//   normalised 0 → max time (slowest)
//   normalised 1 → min time (fastest)

void EnvelopeDetector::setAttackKnob (float normalised)
{
    normalised = std::clamp (normalised, 0.0f, 1.0f);
    attackUs_  = kAttackMaxUs * std::pow (kAttackMinUs / kAttackMaxUs, normalised);
    updateAttackCoeff();
}

void EnvelopeDetector::setReleaseKnob (float normalised)
{
    normalised = std::clamp (normalised, 0.0f, 1.0f);
    releaseMs_ = kReleaseMaxMs * std::pow (kReleaseMinMs / kReleaseMaxMs, normalised);
    updateReleaseCoeffs();
}

//==============================================================================
void EnvelopeDetector::setAttackUs (float microseconds)
{
    attackUs_ = std::clamp (microseconds, kAttackMinUs, kAttackMaxUs);
    updateAttackCoeff();
}

void EnvelopeDetector::setReleaseMs (float milliseconds)
{
    releaseMs_ = std::clamp (milliseconds, kReleaseMinMs, kReleaseMaxMs);
    updateReleaseCoeffs();
}

//==============================================================================
float EnvelopeDetector::process (float input)
{
    const float rect = std::abs (input);

    // Fast stage — tracks transients, releases at the knob setting
    if (rect > envFast_)
        envFast_ += attackCoeff_ * (rect - envFast_);
    else
        envFast_ += releaseFastCoeff_ * (rect - envFast_);

    // Slow stage — tracks sustained level, releases N× slower
    if (rect > envSlow_)
        envSlow_ += attackCoeff_ * (rect - envSlow_);
    else
        envSlow_ += releaseSlowCoeff_ * (rect - envSlow_);

    // Program-dependent output: whichever stage is louder wins.
    // Short hits → fast stage dominates → quick release.
    // Sustained signal → slow stage charges up → longer tail.
    return std::max (envFast_, envSlow_);
}

//==============================================================================
void EnvelopeDetector::updateAttackCoeff()
{
    const auto fs  = static_cast<float> (sampleRate_);
    const float tau = attackUs_ * 1e-6f;
    attackCoeff_ = 1.0f - std::exp (-1.0f / (fs * tau));
}

void EnvelopeDetector::updateReleaseCoeffs()
{
    const auto fs       = static_cast<float> (sampleRate_);
    const float tauFast = releaseMs_ * 0.001f;
    const float tauSlow = releaseMs_ * kSlowReleaseFactor * 0.001f;

    releaseFastCoeff_ = 1.0f - std::exp (-1.0f / (fs * tauFast));
    releaseSlowCoeff_ = 1.0f - std::exp (-1.0f / (fs * tauSlow));
}
