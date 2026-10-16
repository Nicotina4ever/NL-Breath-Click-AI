#include "processor.h"

#include <algorithm>
#include <cmath>

#include "cids.h"
#include "parameters.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "runtime_state.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace BreathClick {

namespace {

// Percorso del modello VAD accanto al modulo del plugin.
std::wstring resolveModelPath() {
#ifdef _WIN32
    static int anchor = 0;
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&anchor),
            &module)) {
        return {};
    }

    wchar_t path[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};

    std::wstring full(path, length);
    const size_t slash = full.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    return full.substr(0, slash) + L"\\models\\breath-detector.onnx";
#else
    return {};
#endif
}

float dbToGain(float db) {
    return std::pow(10.0f, db / 20.0f);
}

float clampf(float value, float lo, float hi) {
    return value < lo ? lo : (value > hi ? hi : value);
}

} // namespace

BreathClickProcessor::BreathClickProcessor() {
    setControllerClass(kBreathClickControllerUID);
}

FUnknown* BreathClickProcessor::createInstance(void* /*context*/) {
    return static_cast<IAudioProcessor*>(new BreathClickProcessor());
}

tresult PLUGIN_API BreathClickProcessor::initialize(FUnknown* context) {
    const tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) {
        return result;
    }

    addAudioInput(STR16("Audio In"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Audio Out"), SpeakerArr::kStereo);

    Runtime::setEngineNote("in attesa della configurazione dell'host");
    Runtime::setDeviceLabel("inizializzazione...");
    Runtime::setVadStatus("inizializzazione...");
    return kResultOk;
}

tresult PLUGIN_API BreathClickProcessor::terminate() {
    releaseEngine();
    return AudioEffect::terminate();
}

tresult PLUGIN_API BreathClickProcessor::setActive(TBool state) {
    if (state) {
        if (!enginePrepared_) {
            prepareEngine();
        }
    } else {
        releaseEngine();
    }
    active_ = state != 0;
    return AudioEffect::setActive(state);
}

tresult PLUGIN_API BreathClickProcessor::setupProcessing(ProcessSetup& setup) {
    sampleRate_ = setup.sampleRate > 0.0 ? setup.sampleRate : 48000.0;
    maxBlockSize_ = std::max<int32>(64, setup.maxSamplesPerBlock);

    // Buffer preallocati: process() non deve mai allocare.
    silentBuffer_.assign(static_cast<size_t>(maxBlockSize_), 0.0f);
    channelPointers_.assign(64, nullptr);

    const tresult result = AudioEffect::setupProcessing(setup);
    if (result != kResultOk) {
        return result;
    }

    // Il sample rate e' cambiato: il motore va ricostruito.
    if (active_) {
        releaseEngine();
        prepareEngine();
    } else {
        enginePrepared_ = false;
    }
    return kResultOk;
}

tresult PLUGIN_API BreathClickProcessor::setProcessing(TBool state) {
    if (state) {
        if (!enginePrepared_) {
            prepareEngine();
        }
        engine_.resetDetectionState();
        currentGain_ = 1.0f;
    }
    // AudioEffect::setProcessing restituisce kNotImplemented: qui il plugin
    // gestisce davvero lo stato di processamento, quindi risponde kResultOk.
    return kResultOk;
}

tresult PLUGIN_API BreathClickProcessor::canProcessSampleSize(int32 symbolicSampleSize) {
    return symbolicSampleSize == kSample32 ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API BreathClickProcessor::setBusArrangements(SpeakerArrangement* inputs,
                                                            int32 numIns,
                                                            SpeakerArrangement* outputs,
                                                            int32 numOuts) {
    if (numIns == 1 && numOuts == 1 && inputs[0] == outputs[0]) {
        return AudioEffect::setBusArrangements(inputs, numIns, outputs, numOuts);
    }
    // Si accetta mono o stereo purché coerenti fra ingresso e uscita.
    if (numIns == 1 && numOuts == 1 && inputs[0] == SpeakerArr::kMono &&
        outputs[0] == SpeakerArr::kMono) {
        return AudioEffect::setBusArrangements(inputs, numIns, outputs, numOuts);
    }
    return kResultFalse;
}

void BreathClickProcessor::prepareEngine() {
    if (enginePrepared_) {
        return;
    }

    if (vadModelPath_.empty()) {
        vadModelPath_ = resolveModelPath();
    }

    // I parametri correnti vengono passati al motore prima di avviare il thread.
    EngineParameters parameters;
    parameters.mode = mode_.load(std::memory_order_relaxed);
    parameters.device = device_.load(std::memory_order_relaxed);
    parameters.breathThreshold = breathThreshold_.load(std::memory_order_relaxed);
    parameters.clickThreshold = clickThreshold_.load(std::memory_order_relaxed);
    parameters.breathSensitivity = breathSensitivity_.load(std::memory_order_relaxed);
    parameters.clickSensitivity = clickSensitivity_.load(std::memory_order_relaxed);
    parameters.minBreathMs = static_cast<int>(minBreathMs_.load(std::memory_order_relaxed));
    parameters.minClickMs = static_cast<int>(minClickMs_.load(std::memory_order_relaxed));

    engine_.setParameters(parameters);
    engine_.prepare(sampleRate_, vadModelPath_);
    enginePrepared_ = true;
    publishStatus();
}

void BreathClickProcessor::releaseEngine() {
    if (!enginePrepared_) {
        return;
    }
    engine_.release();
    enginePrepared_ = false;

    Runtime::counters().engineRunning.store(false, std::memory_order_relaxed);
}

void BreathClickProcessor::publishStatus() {
    // Non c'e' piu' un dispositivo da scegliere: il rilevamento e' tutto DSP e
    // gira su CPU. Restano le etichette per la GUI, con un valore solo.
    Runtime::setDeviceLabel("CPU");
    Runtime::setVadStatus(engine_.vadStatus());

    Runtime::Counters& counters = Runtime::counters();
    counters.deviceIndicator.store(
        static_cast<int>(Runtime::DeviceIndicator::Cpu), std::memory_order_relaxed);
    counters.gpuFallback.store(false, std::memory_order_relaxed);

    Runtime::setEngineNote("Elaborazione DSP su CPU (nessun modello esterno).");
}

void BreathClickProcessor::applyParameterChanges(IParameterChanges* changes) {
    if (!changes) {
        return;
    }

    const int32 count = changes->getParameterCount();
    for (int32 i = 0; i < count; ++i) {
        IParamValueQueue* queue = changes->getParameterData(i);
        if (!queue) {
            continue;
        }

        const ParamID id = queue->getParameterId();
        const int32 pointCount = queue->getPointCount();
        if (pointCount <= 0) {
            continue;
        }

        // Si applica l'ultimo valore del blocco: l'analisi lavora comunque a
        // finestre di decine di millisecondi, quindi una risoluzione piu' fine
        // non porterebbe alcun beneficio percepibile.
        ParamValue value = 0.0;
        int32 sampleOffset = 0;
        if (queue->getPoint(pointCount - 1, sampleOffset, value) != kResultOk) {
            continue;
        }
        const double normalized = std::clamp(static_cast<double>(value), 0.0, 1.0);

        switch (id) {
            case kBypassId:           bypass_.store(bypassFromNormalized(normalized), std::memory_order_relaxed); break;
            case kDirectEditId:       directEdit_.store(directEditFromNormalized(normalized), std::memory_order_relaxed); break;
            case kModeId:             mode_.store(modeFromNormalized(normalized), std::memory_order_relaxed); break;
            case kBreathThresholdId:  breathThreshold_.store(thresholdFromNormalized(normalized) / 100.0f, std::memory_order_relaxed); break;
            case kClickThresholdId:   clickThreshold_.store(thresholdFromNormalized(normalized) / 100.0f, std::memory_order_relaxed); break;
            case kBreathReductionId:  breathReductionDb_.store(reductionFromNormalized(normalized), std::memory_order_relaxed); break;
            case kClickReductionId:   clickReductionDb_.store(reductionFromNormalized(normalized), std::memory_order_relaxed); break;
            case kBreathSensitivityId: breathSensitivity_.store(sensitivityFromNormalized(normalized) / 100.0f, std::memory_order_relaxed); break;
            case kClickSensitivityId: clickSensitivity_.store(sensitivityFromNormalized(normalized) / 100.0f, std::memory_order_relaxed); break;
            case kAttackId:           attackMs_.store(attackFromNormalized(normalized), std::memory_order_relaxed); break;
            case kReleaseId:          releaseMs_.store(releaseFromNormalized(normalized), std::memory_order_relaxed); break;
            case kMinBreathLengthId:  minBreathMs_.store(minBreathLengthFromNormalized(normalized), std::memory_order_relaxed); break;
            case kMinClickLengthId:   minClickMs_.store(minClickLengthFromNormalized(normalized), std::memory_order_relaxed); break;
            case kDeviceId:           device_.store(deviceFromNormalized(normalized), std::memory_order_relaxed); break;
            default: break;
        }

        Runtime::setParameterValue(static_cast<int>(id), normalized);
    }

    if (count > 0) {
        Runtime::bumpParameterRevision();

        // Il cambio di dispositivo richiede di riaprire il modello: si fa qui,
        // fuori dal percorso critico, solo se la richiesta e' cambiata davvero.
        if (enginePrepared_) {
            EngineParameters parameters;
            parameters.mode = mode_.load(std::memory_order_relaxed);
            parameters.device = device_.load(std::memory_order_relaxed);
            parameters.breathThreshold = breathThreshold_.load(std::memory_order_relaxed);
            parameters.clickThreshold = clickThreshold_.load(std::memory_order_relaxed);
            parameters.breathSensitivity = breathSensitivity_.load(std::memory_order_relaxed);
            parameters.clickSensitivity = clickSensitivity_.load(std::memory_order_relaxed);
            parameters.minBreathMs = static_cast<int>(minBreathMs_.load(std::memory_order_relaxed));
            parameters.minClickMs = static_cast<int>(minClickMs_.load(std::memory_order_relaxed));
            engine_.setParameters(parameters);
        }
    }
}

tresult PLUGIN_API BreathClickProcessor::process(ProcessData& data) {
    // ---------------------------------------------------------------------
    //  Percorso critico: nessuna allocazione, nessun lock, nessun I/O.
    // ---------------------------------------------------------------------
    applyParameterChanges(data.inputParameterChanges);

    if (data.numSamples <= 0 || data.numInputs == 0 || data.numOutputs == 0) {
        return kResultOk;
    }

    const int32 numInputChannels = data.inputs[0].numChannels;
    const int32 numOutputChannels = data.outputs[0].numChannels;
    const int32 numSamples = data.numSamples;

    if (numInputChannels <= 0 || numOutputChannels <= 0) {
        return kResultOk;
    }

    // Puntatori di ingresso validi: in VST3 un canale silenzioso puo' avere
    // buffer nullo. Si sostituisce con un buffer di zeri preallocato, altrimenti
    // il downmix leggerebbe memoria non valida.
    const int32 channelsToMix = std::min(numInputChannels, static_cast<int32>(channelPointers_.size()));
    for (int32 channel = 0; channel < channelsToMix; ++channel) {
        const float* source = data.inputs[0].channelBuffers32[channel];
        channelPointers_[static_cast<size_t>(channel)] =
            source ? source : silentBuffer_.data();
    }

    // L'analisi riceve SEMPRE l'audio, anche in bypass: se si fermasse, al
    // rientro il rilevatore ripartirebbe da uno stato vuoto e servirebbero
    // centinaia di millisecondi prima di tornare operativo.
    engine_.pushAudio(channelPointers_.data(), channelsToMix, numSamples);

    Runtime::Counters& counters = Runtime::counters();
    counters.inputLevelDb.store(engine_.levelDb(), std::memory_order_relaxed);
    counters.breathScore.store(engine_.breathScore(), std::memory_order_relaxed);
    counters.clickScore.store(engine_.clickScore(), std::memory_order_relaxed);
    counters.noiseFloorDb.store(engine_.noiseFloorDb(), std::memory_order_relaxed);
    counters.breathActive.store(engine_.breathActive(), std::memory_order_relaxed);
    counters.clickActive.store(engine_.clickActive(), std::memory_order_relaxed);
    counters.engineRunning.store(engine_.isRunning(), std::memory_order_relaxed);
    counters.breathCount.store(engine_.breathCount(), std::memory_order_relaxed);
    counters.clickCount.store(engine_.clickCount(), std::memory_order_relaxed);

    const bool bypass = bypass_.load(std::memory_order_relaxed);
    const bool directEdit = directEdit_.load(std::memory_order_relaxed);
    const bool processAudio = !bypass && directEdit;

    // ---------------------------------------------------- guadagno obiettivo
    float targetGain = 1.0f;
    if (processAudio) {
        const int mode = mode_.load(std::memory_order_relaxed);
        const bool breathEngaged =
            (mode == 0 || mode == 2) && engine_.breathActive();
        const bool clickEngaged =
            (mode == 1 || mode == 2) && engine_.clickActive();

        if (breathEngaged) {
            targetGain = std::min(targetGain, dbToGain(breathReductionDb_.load(std::memory_order_relaxed)));
        }
        if (clickEngaged) {
            targetGain = std::min(targetGain, dbToGain(clickReductionDb_.load(std::memory_order_relaxed)));
        }
    }
    targetGain = clampf(targetGain, 0.0f, 1.0f);

    // ------------------------------------------------------------ smoothing
    const float attackSeconds = std::max(0.001f, attackMs_.load(std::memory_order_relaxed) * 0.001f);
    const float releaseSeconds = std::max(0.005f, releaseMs_.load(std::memory_order_relaxed) * 0.001f);
    const float sampleRate = static_cast<float>(sampleRate_);
    const float attackCoefficient = std::exp(-1.0f / (attackSeconds * sampleRate));
    const float releaseCoefficient = std::exp(-1.0f / (releaseSeconds * sampleRate));

    if (!processAudio) {
        // Pass-through esatto quando si esce dal percorso di correzione.
        currentGain_ = 1.0f;
        for (int32 channel = 0; channel < numOutputChannels; ++channel) {
            float* out = data.outputs[0].channelBuffers32[channel];
            if (!out) continue;
            const float* in = channel < numInputChannels
                ? data.inputs[0].channelBuffers32[channel]
                : nullptr;
            if (in && in != out) {
                for (int32 i = 0; i < numSamples; ++i) out[i] = in[i];
            } else if (!in) {
                for (int32 i = 0; i < numSamples; ++i) out[i] = 0.0f;
            }
        }
        counters.gainReductionDb.store(0.0f, std::memory_order_relaxed);
        return kResultOk;
    }

    // Riferimenti estratti una volta sola: il ciclo interno resta pulito.
    const float* input0 = numInputChannels > 0 ? data.inputs[0].channelBuffers32[0] : nullptr;
    const float* input1 = numInputChannels > 1 ? data.inputs[0].channelBuffers32[1] : nullptr;
    float* output0 = numOutputChannels > 0 ? data.outputs[0].channelBuffers32[0] : nullptr;
    float* output1 = numOutputChannels > 1 ? data.outputs[0].channelBuffers32[1] : nullptr;

    float minimumGain = currentGain_;

    for (int32 i = 0; i < numSamples; ++i) {
        const float coefficient = targetGain < currentGain_ ? attackCoefficient : releaseCoefficient;
        currentGain_ = targetGain + (currentGain_ - targetGain) * coefficient;
        minimumGain = std::min(minimumGain, currentGain_);

        if (output0) {
            const float sample = input0 ? input0[i] : 0.0f;
            output0[i] = sample * currentGain_;
        }
        if (output1) {
            const float sample = input1 ? input1[i] : (input0 ? input0[i] : 0.0f);
            output1[i] = sample * currentGain_;
        }
    }

    // Canali oltre i due gestiti direttamente (configurazioni multicanale non
    // tipiche per questo plugin): copia attenuata o silenzio.
    for (int32 channel = 2; channel < numOutputChannels; ++channel) {
        float* out = data.outputs[0].channelBuffers32[channel];
        if (!out) continue;
        const float* in = channel < numInputChannels
            ? data.inputs[0].channelBuffers32[channel]
            : nullptr;
        for (int32 i = 0; i < numSamples; ++i) {
            out[i] = (in ? in[i] : 0.0f) * currentGain_;
        }
    }

    counters.gainReductionDb.store(
        minimumGain < 0.9999f ? 20.0f * std::log10(std::max(minimumGain, 1.0e-6f)) : 0.0f,
        std::memory_order_relaxed);

    return kResultOk;
}

// ---------------------------------------------------------------------------
//  Stato del plugin
// ---------------------------------------------------------------------------
tresult PLUGIN_API BreathClickProcessor::getState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    // I valori autorevoli vivono nel controller, che li pubblica in
    // Runtime::parameterValue a ogni cambiamento.
    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        float value = static_cast<float>(Runtime::parameterValue(i));
        int32 written = 0;
        if (state->write(&value, sizeof(float), &written) != kResultOk ||
            written != static_cast<int32>(sizeof(float))) {
            return kResultFalse;
        }
    }
    return kResultOk;
}

tresult PLUGIN_API BreathClickProcessor::setState(IBStream* state) {
    if (!state) {
        return kResultFalse;
    }

    double values[kParamCount];
    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        float value = 0.0f;
        int32 read = 0;
        if (state->read(&value, sizeof(float), &read) != kResultOk ||
            read != static_cast<int32>(sizeof(float))) {
            return kResultFalse;
        }
        values[i] = std::clamp(static_cast<double>(value), 0.0, 1.0);
    }

    bypass_.store(bypassFromNormalized(values[kBypassId]), std::memory_order_relaxed);
    directEdit_.store(directEditFromNormalized(values[kDirectEditId]), std::memory_order_relaxed);
    mode_.store(modeFromNormalized(values[kModeId]), std::memory_order_relaxed);
    breathThreshold_.store(thresholdFromNormalized(values[kBreathThresholdId]) / 100.0f, std::memory_order_relaxed);
    clickThreshold_.store(thresholdFromNormalized(values[kClickThresholdId]) / 100.0f, std::memory_order_relaxed);
    breathReductionDb_.store(reductionFromNormalized(values[kBreathReductionId]), std::memory_order_relaxed);
    clickReductionDb_.store(reductionFromNormalized(values[kClickReductionId]), std::memory_order_relaxed);
    breathSensitivity_.store(sensitivityFromNormalized(values[kBreathSensitivityId]) / 100.0f, std::memory_order_relaxed);
    clickSensitivity_.store(sensitivityFromNormalized(values[kClickSensitivityId]) / 100.0f, std::memory_order_relaxed);
    attackMs_.store(attackFromNormalized(values[kAttackId]), std::memory_order_relaxed);
    releaseMs_.store(releaseFromNormalized(values[kReleaseId]), std::memory_order_relaxed);
    minBreathMs_.store(minBreathLengthFromNormalized(values[kMinBreathLengthId]), std::memory_order_relaxed);
    minClickMs_.store(minClickLengthFromNormalized(values[kMinClickLengthId]), std::memory_order_relaxed);
    device_.store(deviceFromNormalized(values[kDeviceId]), std::memory_order_relaxed);

    for (int i = 0; i < static_cast<int>(kParamCount); ++i) {
        Runtime::setParameterValue(i, values[i]);
    }
    Runtime::bumpParameterRevision();

    // Il sample rate non e' noto prima di setupProcessing: se il motore e' gia'
    // pronto si aggiornano i parametri, altrimenti verranno letti alla
    // creazione.
    if (enginePrepared_) {
        EngineParameters parameters;
        parameters.mode = mode_.load(std::memory_order_relaxed);
        parameters.device = device_.load(std::memory_order_relaxed);
        parameters.breathThreshold = breathThreshold_.load(std::memory_order_relaxed);
        parameters.clickThreshold = clickThreshold_.load(std::memory_order_relaxed);
        parameters.breathSensitivity = breathSensitivity_.load(std::memory_order_relaxed);
        parameters.clickSensitivity = clickSensitivity_.load(std::memory_order_relaxed);
        parameters.minBreathMs = static_cast<int>(minBreathMs_.load(std::memory_order_relaxed));
        parameters.minClickMs = static_cast<int>(minClickMs_.load(std::memory_order_relaxed));
        engine_.setParameters(parameters);
    }

    return kResultOk;
}

} // namespace BreathClick
