#pragma once

#include <algorithm>
#include <cmath>

/**
 * Nonlinear FET gain element modelling a JFET variable-resistance attenuator.
 *
 * Two physically-motivated nonlinearities:
 *
 * 1. Square-law gain curve
 *    Real JFETs follow Rds = R0 / (1 - Vgs/Vp)^2 in the ohmic region.
 *    This softens the commanded gain reduction vs. a linear VCA —
 *    heavy GR is slightly less than commanded, light GR is nearly exact.
 *    The bias parameter blends between linear (VCA) and full square-law (FET).
 *
 * 2. Signal-dependent 2nd-harmonic distortion
 *    The JFET drain current equation Id = k[2(Vgs-Vp)Vds - Vds^2]
 *    contains a Vds^2 term.  Since the audio signal IS Vds, this creates
 *    even-order harmonics whose level scales with GR depth:
 *    more gain reduction = more harmonic content.
 *
 * Mono.  For stereo-linked operation, instantiate one per channel and
 * feed both the same gainReductionDb value.
 *
 * No JUCE dependency.  No dynamic allocation.  Real-time safe.  C++17.
 */
class FetGainCell
{
public:
    FetGainCell() = default;

    void prepare (double sampleRate);
    void reset();

    /**
     * Operating-point bias.
     *   0 = clean / VCA-like  (linear gain, no harmonics)
     *   1 = hot / full FET    (square-law curve + max even-harmonic distortion)
     */
    void setBias (float bias);

    /**
     * Process one audio sample through the FET gain element.
     * @param input           Audio sample (pre-gain-reduction)
     * @param gainReductionDb Commanded GR from the gain computer (dB, <= 0)
     * @return                Audio with FET-coloured gain applied
     */
    float process (float input, float gainReductionDb);

    /** Actual gain applied on the most recent sample (dB, for metering). */
    float getLastGainDb() const { return lastGainDb_; }

private:
    float dcBlock (float x);

    double sampleRate_ = 44100.0;
    float  bias_       = 0.5f;
    float  lastGainDb_ = 0.0f;

    // DC blocker state  (y[n] = x[n] - x[n-1] + R * y[n-1])
    float dcX1_ = 0.0f;
    float dcY1_ = 0.0f;
    float dcR_  = 0.995f;

    // ---- Tuning constants (matched to 1176 THD measurements) ---------------

    // Square-law exponent applied to the GR amount.
    // >1 makes heavy GR softer than commanded;  1.0 = perfectly linear (VCA).
    static constexpr float kFetExponent = 1.15f;

    // Peak depth of the signal-dependent modulation.
    // Sets THD at full GR + full bias to ~2-3 % with a 0 dBFS sine.
    static constexpr float kDistortionDepth = 0.08f;

    // DC-blocker cutoff, Hz (matches 1176 output coupling capacitor).
    static constexpr float kDcBlockHz = 5.0f;
};
