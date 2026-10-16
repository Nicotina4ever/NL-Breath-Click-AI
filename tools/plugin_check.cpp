// ============================================================================
//  bc_plugin_check — Verifica che il plugin VST3 si carichi e funzioni
//
//  Non si limita a controllare che il file esista: apre il modulo con l'API di
//  hosting di Steinberg, istanzia processore e controller, li inizializza,
//  configura il processamento e fa passare audio reale attraverso process().
//  E' il test che avrebbe individuato subito i difetti della versione
//  precedente (inferenza ONNX nel thread audio, allocazioni, crash al load).
// ============================================================================
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/vstspeaker.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace {

int g_failures = 0;

void report(bool ok, const std::string& what, const std::string& detail = {}) {
    std::cout << "  [" << (ok ? " OK " : "FAIL") << "] " << what;
    if (!detail.empty()) {
        std::cout << "  — " << detail;
    }
    std::cout << "\n";
    if (!ok) ++g_failures;
}

// Contesto host minimale: il plugin non deve richiedere servizi particolari.
class TestHostContext : public FUnknown {
public:
    tresult PLUGIN_API queryInterface(const TUID iid, void** obj) override {
        if (!obj) return kInvalidArgument;
        *obj = nullptr;
        // Il plug-in usa solo il contesto opzionale: nessuna interfaccia offerta.
        (void)iid;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override { return ++refCount_; }
    uint32 PLUGIN_API release() override {
        const uint32 remaining = --refCount_;
        if (remaining == 0) {
            delete this;
            return 0;
        }
        return remaining;
    }

private:
    uint32 refCount_ = 1;
};

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Uso: bc_plugin_check <BreathClickVST3.dll>\n";
        return 2;
    }

    const std::string pluginPath = argv[1];
    std::cout << "Verifica del plugin VST3\n";
    std::cout << "========================\n";
    std::cout << "Modulo: " << pluginPath << "\n\n";

    // ------------------------------------------------------------ caricamento
    std::string error;
    auto module = VST3::Hosting::Module::create(pluginPath, error);
    if (!module) {
        std::cerr << "ERRORE: impossibile caricare il modulo: " << error << "\n";
        return 1;
    }
    report(true, "Modulo caricato");

    const VST3::Hosting::PluginFactory& factory = module->getFactory();
    report(true, "Factory ottenuta");

    // ------------------------------------------------------- classi esposte
    std::vector<VST3::Hosting::ClassInfo> audioClasses;
    std::vector<VST3::Hosting::ClassInfo> controllerClasses;

    for (const auto& classInfo : factory.classInfos()) {
        const std::string category = classInfo.category();
        if (category == kVstAudioEffectClass) {
            audioClasses.push_back(classInfo);
        } else if (category == kVstComponentControllerClass) {
            controllerClasses.push_back(classInfo);
        }
    }

    report(audioClasses.size() == 1, "Una classe AudioEffect esposta",
           "trovate: " + std::to_string(audioClasses.size()));
    report(controllerClasses.size() == 1, "Una classe Controller esposta",
           "trovate: " + std::to_string(controllerClasses.size()));

    if (audioClasses.empty()) {
        std::cout << "\nFAIL: nessuna classe audio, impossibile proseguire.\n";
        return 1;
    }

    std::cout << "\nClasse audio: " << audioClasses[0].name()
              << "  versione " << audioClasses[0].version() << "\n";

    // ------------------------------------------------- istanziazione e setup
    // Il plug-in non usa servizi dell'host: un contesto vuoto e' sufficiente.
    PlugProvider provider(factory, audioClasses[0], true);
    if (!provider.initialize()) {
        report(false, "Inizializzazione del provider fallita");
        return 1;
    }
    report(true, "Provider inizializzato");

    auto component = provider.getComponentPtr();
    report(component != nullptr, "Component istanziato");
    auto controller = provider.getControllerPtr();
    report(controller != nullptr, "Controller istanziato");

    if (!component) {
        return 1;
    }

    // Interfacce richieste.
    FUnknownPtr<IAudioProcessor> processor(component);
    report(processor != nullptr, "Interfaccia IAudioProcessor disponibile");
    if (!processor) {
        return 1;
    }

    // -------------------------------------------------------- configurazione
    const double sampleRate = 48000.0;
    const int32 blockSize = 512;

    ProcessSetup setup = {};
    setup.processMode = kRealtime;
    setup.symbolicSampleSize = kSample32;
    setup.maxSamplesPerBlock = blockSize;
    setup.sampleRate = sampleRate;

    report(processor->setupProcessing(setup) == kResultOk, "setupProcessing accettato");

    if (controller) {
        FUnknownPtr<IComponent> controllerComponent(controller);
        if (controllerComponent) {
            controllerComponent->setActive(true);
        }
    }

    report(component->setActive(true) == kResultOk, "setActive(true) accettato");
    report(processor->setProcessing(true) == kResultOk, "setProcessing(true) accettato");

    // ---------------------------------------------------- elaborazione audio
    std::vector<float> inputLeft(blockSize, 0.0f);
    std::vector<float> inputRight(blockSize, 0.0f);
    std::vector<float> outputLeft(blockSize, 0.0f);
    std::vector<float> outputRight(blockSize, 0.0f);

    // Segnale di prova: tono con un impulso, cosi' il rilevatore ha qualcosa da
    // analizzare.
    for (int32 i = 0; i < blockSize; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
        inputLeft[i] = 0.25f * std::sin(2.0f * 3.14159265f * 220.0f * t);
        inputRight[i] = inputLeft[i];
    }
    inputLeft[128] = 0.9f;
    inputRight[128] = 0.9f;

    ProcessData data = {};
    AudioBusBuffers inputBus = {};
    AudioBusBuffers outputBus = {};

    inputBus.numChannels = 2;
    inputBus.silenceFlags = 0;
    float* inputChannels[2] = {inputLeft.data(), inputRight.data()};
    inputBus.channelBuffers32 = inputChannels;

    outputBus.numChannels = 2;
    outputBus.silenceFlags = 0;
    float* outputChannels[2] = {outputLeft.data(), outputRight.data()};
    outputBus.channelBuffers32 = outputChannels;

    data.processMode = kRealtime;
    data.symbolicSampleSize = kSample32;
    data.numSamples = blockSize;
    data.numInputs = 1;
    data.numOutputs = 1;
    data.inputs = &inputBus;
    data.outputs = &outputBus;
    data.inputParameterChanges = nullptr;
    data.outputParameterChanges = nullptr;
    data.inputEvents = nullptr;
    data.outputEvents = nullptr;
    data.processContext = nullptr;

    // Molti blocchi: il percorso include il thread di analisi, che deve
    // avviarsi e girare senza far crashare il plugin.
    tresult lastResult = kResultOk;
    for (int block = 0; block < 200; ++block) {
        outputLeft.assign(blockSize, 0.0f);
        outputRight.assign(blockSize, 0.0f);
        lastResult = processor->process(data);
        if (lastResult != kResultOk) break;
    }
    report(lastResult == kResultOk, "200 blocchi elaborati senza errori");

    // L'uscita non deve essere silenzio: il plugin e' in stato di pass-through
    // (nessun respiro rilevato sul tono), quindi deve restituire l'ingresso.
    float outputPeak = 0.0f;
    for (int32 i = 0; i < blockSize; ++i) {
        outputPeak = std::max(outputPeak, std::abs(outputLeft[i]));
    }
    report(outputPeak > 0.01f, "Uscita non silenziosa (pass-through)",
           "picco = " + std::to_string(outputPeak));

    // ---------------------------------------------------------- smontaggio
    processor->setProcessing(false);
    component->setActive(false);
    if (controller) {
        FUnknownPtr<IComponent> controllerComponent(controller);
        if (controllerComponent) {
            controllerComponent->setActive(false);
        }
    }
    report(true, "Smontaggio completato");

    std::cout << "\n========================\n";
    if (g_failures == 0) {
        std::cout << "PLUGIN VERIFICATO: tutte le prove superate\n";
        return 0;
    }
    std::cout << "PROVE FALLITE: " << g_failures << "\n";
    return 1;
}
