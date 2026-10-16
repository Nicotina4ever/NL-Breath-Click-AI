#include "controller.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "base/source/fstreamer.h"
#include "cids.h"
#include "editor.h"
#include "parameters.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "runtime_state.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace BreathClick {

namespace {

void setString(String128 destination, const char* text) {
    UString(destination, 128).fromAscii(text);
}

void setStringFromWide(String128 destination, const std::wstring& text) {
    const size_t count = std::min<size_t>(text.size(), 127);
    for (size_t i = 0; i < count; ++i) {
        destination[i] = static_cast<TChar>(text[i]);
    }
    destination[count] = 0;
}

} // namespace

BreathClickController::BreathClickController() {
    // I valori iniziali vengono pubblicati subito: la GUI puo' cosi' disegnare
    // i controlli anche prima che l'host invii il primo cambiamento.
    const double defaults[kParamCount] = {
        ParamDefaults::kBypass,
        ParamDefaults::kDirectEdit,
        ParamDefaults::kMode,
        ParamDefaults::kBreathThreshold,
        ParamDefaults::kClickThreshold,
        ParamDefaults::kBreathReduction,
        ParamDefaults::kClickReduction,
        ParamDefaults::kBreathSensitivity,
        ParamDefaults::kClickSensitivity,
        ParamDefaults::kAttack,
        ParamDefaults::kRelease,
        ParamDefaults::kMinBreathLength,
        ParamDefaults::kMinClickLength,
        ParamDefaults::kDevice};

    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        Runtime::setParameterValue(i, defaults[i]);
    }
}

FUnknown* BreathClickController::createInstance(void* /*context*/) {
    return static_cast<IEditController*>(new BreathClickController());
}

tresult PLUGIN_API BreathClickController::initialize(FUnknown* context) {
    const tresult result = EditControllerEx1::initialize(context);
    if (result != kResultOk) {
        return result;
    }

    auto addSwitch = [this](ParamID id, const char* title, double defaultValue) {
        ParameterInfo info = {};
        info.id = id;
        UString(info.title, 128).fromAscii(title);
        UString(info.units, 128).fromAscii("");
        info.stepCount = 1;
        info.defaultNormalizedValue = defaultValue;
        info.flags = ParameterInfo::kCanAutomate;
        info.unitId = kRootUnitId;
        if (Parameter* parameter = parameters.addParameter(info)) {
            parameter->setPrecision(0);
        }
    };

    auto addSlider = [this](ParamID id, const char* title, const char* units,
                            double defaultValue, int32 stepCount) {
        ParameterInfo info = {};
        info.id = id;
        UString(info.title, 128).fromAscii(title);
        UString(info.units, 128).fromAscii(units);
        info.stepCount = stepCount;
        info.defaultNormalizedValue = defaultValue;
        info.flags = ParameterInfo::kCanAutomate;
        info.unitId = kRootUnitId;
        if (Parameter* parameter = parameters.addParameter(info)) {
            parameter->setPrecision(2);
        }
    };

    addSwitch(kBypassId, "Bypass", ParamDefaults::kBypass);
    addSwitch(kDirectEditId, "Correzione attiva", ParamDefaults::kDirectEdit);
    addSlider(kModeId, "Modalita'", "", ParamDefaults::kMode, 2);
    addSlider(kBreathThresholdId, "Soglia respiri", "%", ParamDefaults::kBreathThreshold, 0);
    addSlider(kClickThresholdId, "Soglia click", "%", ParamDefaults::kClickThreshold, 0);
    addSlider(kBreathReductionId, "Riduzione respiri", "dB", ParamDefaults::kBreathReduction, 0);
    addSlider(kClickReductionId, "Riduzione click", "dB", ParamDefaults::kClickReduction, 0);
    addSlider(kBreathSensitivityId, "Sensibilita' respiri", "%", ParamDefaults::kBreathSensitivity, 0);
    addSlider(kClickSensitivityId, "Sensibilita' click", "%", ParamDefaults::kClickSensitivity, 0);
    addSlider(kAttackId, "Attacco", "ms", ParamDefaults::kAttack, 0);
    addSlider(kReleaseId, "Rilascio", "ms", ParamDefaults::kRelease, 0);
    addSlider(kMinBreathLengthId, "Durata minima respiro", "ms", ParamDefaults::kMinBreathLength, 0);
    addSlider(kMinClickLengthId, "Durata minima click", "ms", ParamDefaults::kMinClickLength, 0);
    addSlider(kDeviceId, "Dispositivo (ONNX)", "", ParamDefaults::kDevice, 2);

    return kResultOk;
}

tresult PLUGIN_API BreathClickController::terminate() {
    return EditControllerEx1::terminate();
}

tresult PLUGIN_API BreathClickController::setParamNormalized(ParamID tag, ParamValue value) {
    const tresult result = EditControllerEx1::setParamNormalized(tag, value);
    if (result == kResultOk) {
        Runtime::setParameterValue(static_cast<int>(tag), value);
        Runtime::bumpParameterRevision();
    }
    return result;
}

tresult PLUGIN_API BreathClickController::getParamStringByValue(ParamID tag,
                                                                ParamValue valueNormalized,
                                                                String128 string) {
    const double value = std::clamp(valueNormalized, 0.0, 1.0);
    wchar_t buffer[128] = {};

    switch (tag) {
        case kBypassId:
            setString(string, bypassFromNormalized(value) ? "Attivo" : "Escluso");
            return kResultOk;

        case kDirectEditId:
            setString(string, directEditFromNormalized(value) ? "Si" : "No");
            return kResultOk;

        case kModeId:
            setString(string, modeName(modeFromNormalized(value)));
            return kResultOk;

        case kDeviceId:
            setString(string, deviceName(deviceFromNormalized(value)));
            return kResultOk;

        case kBreathThresholdId:
        case kClickThresholdId:
            swprintf(buffer, 128, L"%.0f %%", static_cast<double>(thresholdFromNormalized(value)));
            break;

        case kBreathReductionId:
        case kClickReductionId:
            swprintf(buffer, 128, L"%.1f dB", static_cast<double>(reductionFromNormalized(value)));
            break;

        case kBreathSensitivityId:
        case kClickSensitivityId:
            swprintf(buffer, 128, L"%.0f %%", static_cast<double>(sensitivityFromNormalized(value)));
            break;

        case kAttackId:
            swprintf(buffer, 128, L"%.1f ms", static_cast<double>(attackFromNormalized(value)));
            break;

        case kReleaseId:
            swprintf(buffer, 128, L"%.0f ms", static_cast<double>(releaseFromNormalized(value)));
            break;

        case kMinBreathLengthId:
            swprintf(buffer, 128, L"%.0f ms",
                     static_cast<double>(minBreathLengthFromNormalized(value)));
            break;

        case kMinClickLengthId:
            swprintf(buffer, 128, L"%.1f ms",
                     static_cast<double>(minClickLengthFromNormalized(value)));
            break;

        default:
            return EditControllerEx1::getParamStringByValue(tag, valueNormalized, string);
    }

    setStringFromWide(string, buffer);
    return kResultOk;
}

tresult PLUGIN_API BreathClickController::getParamValueByString(ParamID tag,
                                                                TChar* string,
                                                                ParamValue& valueNormalized) {
    if (!string) {
        return kResultFalse;
    }

    // Accetta sia le etichette testuali sia un numero seguito dall'unita'.
    std::wstring text;
    for (int i = 0; string[i] != 0 && i < 128; ++i) {
        text.push_back(static_cast<wchar_t>(string[i]));
    }

    switch (tag) {
        case kBypassId:
        case kDirectEditId:
            if (text == L"Attivo" || text == L"Si" || text == L"1") {
                valueNormalized = 1.0;
                return kResultOk;
            }
            if (text == L"Escluso" || text == L"No" || text == L"0") {
                valueNormalized = 0.0;
                return kResultOk;
            }
            return kResultFalse;

        case kModeId:
            if (text == L"Respiri") { valueNormalized = modeToNormalized(0); return kResultOk; }
            if (text == L"Click") { valueNormalized = modeToNormalized(1); return kResultOk; }
            if (text == L"Respiri + Click") { valueNormalized = modeToNormalized(2); return kResultOk; }
            return kResultFalse;

        case kDeviceId:
            if (text == L"Auto") { valueNormalized = deviceToNormalized(0); return kResultOk; }
            if (text == L"GPU (CUDA)" || text == L"GPU") { valueNormalized = deviceToNormalized(1); return kResultOk; }
            if (text == L"CPU") { valueNormalized = deviceToNormalized(2); return kResultOk; }
            return kResultFalse;

        default:
            break;
    }

    double numeric = 0.0;
    wchar_t* end = nullptr;
    numeric = wcstod(text.c_str(), &end);
    if (end == text.c_str()) {
        return kResultFalse;
    }

    switch (tag) {
        case kBreathThresholdId:
        case kClickThresholdId:
            valueNormalized = thresholdToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kBreathReductionId:
        case kClickReductionId:
            valueNormalized = reductionToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kBreathSensitivityId:
        case kClickSensitivityId:
            valueNormalized = sensitivityToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kAttackId:
            valueNormalized = attackToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kReleaseId:
            valueNormalized = releaseToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kMinBreathLengthId:
            valueNormalized = minBreathLengthToNormalized(static_cast<float>(numeric));
            return kResultOk;
        case kMinClickLengthId:
            valueNormalized = minClickLengthToNormalized(static_cast<float>(numeric));
            return kResultOk;
        default:
            break;
    }

    return EditControllerEx1::getParamValueByString(tag, string, valueNormalized);
}

tresult PLUGIN_API BreathClickController::setComponentState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);

    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        float value = 0.0f;
        if (!streamer.readFloat(value)) {
            return kResultFalse;
        }
        const ParamValue normalized = std::clamp(static_cast<double>(value), 0.0, 1.0);

        // setParamNormalized aggiorna il parametro nell'host E pubblica il
        // valore per la GUI: cosi' i controlli mostrano lo stato caricato dal
        // progetto invece di restare sui valori di default.
        setParamNormalized(static_cast<ParamID>(i), normalized);
    }

    Runtime::bumpParameterRevision();
    return kResultOk;
}

tresult PLUGIN_API BreathClickController::setState(IBStream* state) {
    return setComponentState(state);
}

tresult PLUGIN_API BreathClickController::getState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    IBStreamer streamer(state, kLittleEndian);
    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        const float value = static_cast<float>(getParamNormalized(static_cast<ParamID>(i)));
        if (!streamer.writeFloat(value)) {
            return kResultFalse;
        }
    }
    return kResultOk;
}

IPlugView* PLUGIN_API BreathClickController::createView(FIDString name) {
    if (!name || std::strcmp(name, ViewType::kEditor) != 0) {
        return nullptr;
    }
    return new BreathClickEditor(this);
}

} // namespace BreathClick
