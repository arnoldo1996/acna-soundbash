#pragma once

namespace soundbash::params
{
    // Granular
    inline constexpr const char* grainSize     = "grainSize";
    inline constexpr const char* density       = "density";
    inline constexpr const char* position      = "position";
    inline constexpr const char* pitch         = "pitch";
    inline constexpr const char* spray         = "spray";
    inline constexpr const char* reverse       = "reverse";
    inline constexpr const char* grainMix      = "grainMix";

    // Spectral core
    inline constexpr const char* freeze        = "freeze";
    inline constexpr const char* smear         = "smear";
    inline constexpr const char* morph         = "morph";
    inline constexpr const char* freqShift     = "freqShift";
    inline constexpr const char* spectralMix   = "spectralMix";
    inline constexpr const char* spectralGate  = "spectralGate";
    inline constexpr const char* spectralVectorX = "spectralVectorX";
    inline constexpr const char* spectralVectorY = "spectralVectorY";
    inline constexpr const char* spectralTransient = "spectralTransient";
    inline constexpr const char* fftSize       = "fftSize";

    // Harmonic reconstruction
    inline constexpr const char* harmAmount    = "harmAmount";
    inline constexpr const char* harmTilt      = "harmTilt";
    inline constexpr const char* harmStretch   = "harmStretch";

    // Formant designer
    inline constexpr const char* formantAmount = "formantAmount";
    inline constexpr const char* vowel         = "vowel";
    inline constexpr const char* formantShift  = "formantShift";
    inline constexpr const char* formantQ      = "formantQ";

    // Colour / exciter
    inline constexpr const char* drive         = "drive";
    inline constexpr const char* fold          = "fold";
    inline constexpr const char* exciter       = "exciter";
    inline constexpr const char* exciterTone   = "exciterTone";
    inline constexpr const char* colourMix     = "colourMix";

    // Output
    inline constexpr const char* outputGain    = "outputGain";
    inline constexpr const char* voices        = "voices";
    inline constexpr const char* oversampling  = "oversampling";

    // FX rack
    inline constexpr const char* delayOn       = "delayOn";
    inline constexpr const char* delayTime     = "delayTime";
    inline constexpr const char* delayFeedback = "delayFeedback";
    inline constexpr const char* delayMix      = "delayMix";
    inline constexpr const char* delaySync     = "delaySync";
    inline constexpr const char* delayDivision = "delayDivision";

    inline constexpr const char* chorusOn      = "chorusOn";
    inline constexpr const char* chorusRate    = "chorusRate";
    inline constexpr const char* chorusDepth   = "chorusDepth";
    inline constexpr const char* chorusMix     = "chorusMix";

    inline constexpr const char* reverbOn      = "reverbOn";
    inline constexpr const char* reverbSize    = "reverbSize";
    inline constexpr const char* reverbDamping = "reverbDamping";
    inline constexpr const char* reverbMix     = "reverbMix";

    inline constexpr const char* stereoWidth   = "stereoWidth";
    inline constexpr const char* stereoPan     = "stereoPan";

    inline constexpr const char* phaserOn      = "phaserOn";
    inline constexpr const char* phaserRate    = "phaserRate";
    inline constexpr const char* phaserDepth   = "phaserDepth";
    inline constexpr const char* phaserFeedback = "phaserFeedback";
    inline constexpr const char* phaserMix     = "phaserMix";

    inline constexpr const char* crusherOn     = "crusherOn";
    inline constexpr const char* crusherBits   = "crusherBits";
    inline constexpr const char* crusherDownsample = "crusherDownsample";
    inline constexpr const char* crusherMix    = "crusherMix";

    inline constexpr const char* filterOn      = "filterOn";
    inline constexpr const char* filterMode    = "filterMode";
    inline constexpr const char* filterCutoff  = "filterCutoff";
    inline constexpr const char* filterResonance = "filterResonance";
    inline constexpr const char* filterMix     = "filterMix";

    // Modulation sources
    inline constexpr const char* lfo1Rate      = "lfo1Rate";
    inline constexpr const char* lfo1Shape     = "lfo1Shape";
    inline constexpr const char* lfo1Depth     = "lfo1Depth";
    inline constexpr const char* lfo1Phase     = "lfo1Phase";
    inline constexpr const char* lfo1Sync      = "lfo1Sync";
    inline constexpr const char* lfo1Division  = "lfo1Division";

    inline constexpr const char* lfo2Rate      = "lfo2Rate";
    inline constexpr const char* lfo2Shape     = "lfo2Shape";
    inline constexpr const char* lfo2Depth     = "lfo2Depth";
    inline constexpr const char* lfo2Phase     = "lfo2Phase";
    inline constexpr const char* lfo2Sync      = "lfo2Sync";
    inline constexpr const char* lfo2Division  = "lfo2Division";

    inline constexpr const char* env1Attack    = "env1Attack";
    inline constexpr const char* env1Decay     = "env1Decay";
    inline constexpr const char* env1Sustain   = "env1Sustain";
    inline constexpr const char* env1Release   = "env1Release";

    inline constexpr const char* env2Attack    = "env2Attack";
    inline constexpr const char* env2Decay     = "env2Decay";
    inline constexpr const char* env2Sustain   = "env2Sustain";
    inline constexpr const char* env2Release   = "env2Release";

    inline constexpr const char* stepRate      = "stepRate";
    inline constexpr const char* stepSwing     = "stepSwing";
    inline constexpr const char* stepRandom    = "stepRandom";
    inline constexpr const char* stepGate      = "stepGate";
    inline constexpr const char* stepValue[16] =
    {
        "step1", "step2", "step3", "step4", "step5", "step6", "step7", "step8",
        "step9", "step10", "step11", "step12", "step13", "step14", "step15", "step16"
    };

    inline constexpr const char* randomRate    = "randomRate";
    inline constexpr const char* randomSmooth  = "randomSmooth";
    inline constexpr const char* xyX           = "xyX";
    inline constexpr const char* xyY           = "xyY";

    inline constexpr const char* enableLfo1    = "enableLfo1";
    inline constexpr const char* enableLfo2    = "enableLfo2";
    inline constexpr const char* enableEnv1    = "enableEnv1";
    inline constexpr const char* enableEnv2    = "enableEnv2";
    inline constexpr const char* enableStep    = "enableStep";
    inline constexpr const char* enableRandom  = "enableRandom";
    inline constexpr const char* enableXY      = "enableXY";

    // Modulation matrix
    inline constexpr const char* modSource[8] =
    {
        "modSrc1", "modSrc2", "modSrc3", "modSrc4",
        "modSrc5", "modSrc6", "modSrc7", "modSrc8"
    };

    inline constexpr const char* modDestination[8] =
    {
        "modDst1", "modDst2", "modDst3", "modDst4",
        "modDst5", "modDst6", "modDst7", "modDst8"
    };

    inline constexpr const char* modDepth[8] =
    {
        "modDepth1", "modDepth2", "modDepth3", "modDepth4",
        "modDepth5", "modDepth6", "modDepth7", "modDepth8"
    };
}
