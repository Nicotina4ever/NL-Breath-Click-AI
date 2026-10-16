// ============================================================================
//  parameters.h — Tabella dei parametri del plugin
//
//  Unica fonte di verita': la usano processore, controller e GUI.
//  Rispetto alla versione precedente:
//    * le unita' dichiarate corrispondono ai valori reali (niente piu'
//      "0.6500 %" al posto di "65 %", ne' "0.18 ms" al posto di "9.8 ms");
//    * il parametro Marker Mode, che non era letto da nessuno, e' stato
//      sostituito da Device (Auto/GPU/CPU), realmente utilizzato;
//    * Direct Edit non e' piu' un secondo bypass nascosto: e' documentato e
//      separato da Bypass.
// ============================================================================
#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "pluginterfaces/vst/vsttypes.h"

namespace BreathClick {

using Steinberg::Vst::ParamID;

enum ParamId : ParamID {
    kBypassId = 0,
    kDirectEditId = 1,
    kModeId = 2,
    kBreathThresholdId = 3,
    kClickThresholdId = 4,
    kBreathReductionId = 5,
    kClickReductionId = 6,
    kBreathSensitivityId = 7,
    kClickSensitivityId = 8,
    kAttackId = 9,
    kReleaseId = 10,
    kMinBreathLengthId = 11,
    kMinClickLengthId = 12,
    kDeviceId = 13,

    kParamCount = 14,
    kRootUnitId = 0
};

// --- Bypass ---------------------------------------------------------------
inline bool bypassFromNormalized(double value) { return value > 0.5; }

// --- Direct Edit ----------------------------------------------------------
inline bool directEditFromNormalized(double value) { return value > 0.5; }

// --- Mode: 0 = Breath, 1 = Click, 2 = Both --------------------------------
inline int modeFromNormalized(double value) {
    const int index = static_cast<int>(std::lround(std::clamp(value, 0.0, 1.0) * 2.0));
    return std::clamp(index, 0, 2);
}
inline double modeToNormalized(int mode) {
    return std::clamp(mode, 0, 2) / 2.0;
}

// --- Device: 0 = Auto, 1 = GPU, 2 = CPU -----------------------------------
inline int deviceFromNormalized(double value) {
    const int index = static_cast<int>(std::lround(std::clamp(value, 0.0, 1.0) * 2.0));
    return std::clamp(index, 0, 2);
}
inline double deviceToNormalized(int device) {
    return std::clamp(device, 0, 2) / 2.0;
}

// --- Soglie in percentuale ------------------------------------------------
inline double thresholdToNormalized(float percent) {
    return std::clamp(percent / 100.0, 0.0, 1.0);
}
inline float thresholdFromNormalized(double value) {
    return static_cast<float>(std::clamp(value, 0.0, 1.0) * 100.0);
}

// --- Riduzione in dB (0 .. -30) -------------------------------------------
inline double reductionToNormalized(float db) {
    return std::clamp((0.0f - db) / 30.0, 0.0, 1.0);
}
inline float reductionFromNormalized(double value) {
    return static_cast<float>(-std::clamp(value, 0.0, 1.0) * 30.0);
}

// --- Sensibilita' in percentuale ------------------------------------------
inline double sensitivityToNormalized(float percent) {
    return std::clamp(percent / 100.0, 0.0, 1.0);
}
inline float sensitivityFromNormalized(double value) {
    return static_cast<float>(std::clamp(value, 0.0, 1.0) * 100.0);
}

// --- Tempi in millisecondi ------------------------------------------------
inline double attackToNormalized(float ms) {
    return std::clamp((ms - 1.0f) / 49.0, 0.0, 1.0);          // 1 .. 50 ms
}
inline float attackFromNormalized(double value) {
    return static_cast<float>(1.0 + std::clamp(value, 0.0, 1.0) * 49.0);
}

inline double releaseToNormalized(float ms) {
    return std::clamp((ms - 20.0f) / 480.0, 0.0, 1.0);         // 20 .. 500 ms
}
inline float releaseFromNormalized(double value) {
    return static_cast<float>(20.0 + std::clamp(value, 0.0, 1.0) * 480.0);
}

// --- Durate minime --------------------------------------------------------
inline double minBreathLengthToNormalized(float ms) {
    return std::clamp((ms - 30.0f) / 270.0, 0.0, 1.0);         // 30 .. 300 ms
}
inline float minBreathLengthFromNormalized(double value) {
    return static_cast<float>(30.0 + std::clamp(value, 0.0, 1.0) * 270.0);
}

inline double minClickLengthToNormalized(float ms) {
    return std::clamp((ms - 1.0f) / 19.0, 0.0, 1.0);           // 1 .. 20 ms
}
inline float minClickLengthFromNormalized(double value) {
    return static_cast<float>(1.0 + std::clamp(value, 0.0, 1.0) * 19.0);
}

// ---------------------------------------------------------------------------
//  Valori predefiniti (normalizzati)
// ---------------------------------------------------------------------------
struct ParamDefaults {
    static constexpr double kBypass = 0.0;
    static constexpr double kDirectEdit = 1.0;
    static constexpr double kMode = 0.5;              // Both
    static constexpr double kBreathThreshold = 0.55;  // 55 %
    static constexpr double kClickThreshold = 0.55;   // 55 %
    static constexpr double kBreathReduction = 0.60;  // -18 dB
    static constexpr double kClickReduction = 1.00;   // -30 dB
    static constexpr double kBreathSensitivity = 0.50;
    static constexpr double kClickSensitivity = 0.50;
    static constexpr double kAttack = 0.14;           // ~8 ms
    static constexpr double kRelease = 0.13;          // ~82 ms
    static constexpr double kMinBreathLength = 0.22;  // ~90 ms
    static constexpr double kMinClickLength = 0.05;   // ~2 ms
    static constexpr double kDevice = 0.0;            // Auto
};

inline const char* modeName(int mode) {
    switch (mode) {
        case 0: return "Respiri";
        case 1: return "Click";
        default: return "Respiri + Click";
    }
}

inline const char* deviceName(int device) {
    switch (device) {
        case 1: return "GPU (CUDA)";
        case 2: return "CPU";
        default: return "Auto";
    }
}

} // namespace BreathClick
