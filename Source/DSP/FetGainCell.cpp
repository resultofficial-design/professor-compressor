#include "FetGainCell.h"

static constexpr float kLn10Over20 = 0.11512925f;   // ln(10) / 20
static constexpr float kTwoPi      = 6.2831853f;

//==============================================================================
void FetGainCell::prepare (double sampleRate)
{
    sampleRate_ = sampleRate;
    dcR_ = 1.0f - kTwoPi * kDcBlockHz / static_cast<float> (sampleRate);
    reset();
}

void FetGainCell::reset()
{
    dcX1_       = 0.0f;
    dcY1_       = 0.0f;
    lastGainDb_ = 0.0f;
}

void FetGainCell::setBias (float bias)
{
    bias_ = std::clamp (bias, 0.0f, 1.0f);
}

//==============================================================================
float FetGainCell::process (float input, float gainReductionDb)
{
    gainReductionDb = std::clamp (gainReductionDb, -60.0f, 0.0f);

    // ---- 1. Gain curve: linear (VCA) vs square-law (FET) -------------------
    //
    //  linearGain = exact dB→linear conversion  (what a VCA would do)
    //  fetGain    = softened by JFET Rds ∝ 1/(1-Vgs/Vp)^2 square-law
    //  actualGain = bias-blended between the two

    const float linearGain = std::exp (gainReductionDb * kLn10Over20);
    const float grAmount   = 1.0f - linearGain;           // 0 = no GR … ~1 = full

    // pow(grAmount, exp>1) compresses the GR curve at the heavy end,
    // exactly as a real FET pushes back at high control voltages.
    const float fetGrAmount = std::pow (grAmount + 1e-10f, kFetExponent);
    const float fetGain     = 1.0f - fetGrAmount;

    const float actualGain = linearGain + bias_ * (fetGain - linearGain);

    // ---- 2. Signal-dependent FET distortion --------------------------------
    //
    //  JFET ohmic region:  Id = k [ 2(Vgs-Vp)·Vds  −  Vds² ]
    //                                  ↑ linear        ↑ 2nd harmonic
    //
    //  Model:  out = in · gain · (1 − d·in)
    //             = gain·in − gain·d·in²
    //  The in² term generates 2nd-harmonic + DC.
    //  d scales with GR depth and bias so distortion rises with compression.

    const float distDepth  = grAmount * bias_ * kDistortionDepth;
    const float modulation = std::clamp (1.0f - distDepth * input, 0.05f, 2.0f);

    float output = input * actualGain * modulation;

    // ---- 3. DC blocker (in² generates a DC offset) -------------------------
    output = dcBlock (output);

    lastGainDb_ = 20.0f * std::log10 (actualGain + 1e-30f);
    return output;
}

//==============================================================================
float FetGainCell::dcBlock (float x)
{
    // Standard 1st-order DC-blocking filter
    const float y = x - dcX1_ + dcR_ * dcY1_;
    dcX1_ = x;
    dcY1_ = y;
    return y;
}
