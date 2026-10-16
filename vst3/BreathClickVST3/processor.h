// ============================================================================
//  processor.h — Audio processor VST3
//
//  process() non alloca, non prende lock, non scrive su file, non esegue
//  inferenza e non lancia eccezioni. Tutto il lavoro pesante e' demandato ad
//  AnalysisEngine, che gira su un thread dedicato.
// ============================================================================
#pragma once

#include <atomic>
#include <string>
#include <vector>

#include "analysis_engine.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

namespace BreathClick {

class BreathClickProcessor : public Steinberg::Vst::AudioEffect {
public:
    BreathClickProcessor();
    ~BreathClickProcessor() override = default;

    static Steinberg::FUnknown* createInstance(void* context);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) override;
    Steinberg::tresult PLUGIN_API setProcessing(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;

    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement* inputs,
                                                     Steinberg::int32 numIns,
                                                     Steinberg::Vst::SpeakerArrangement* outputs,
                                                     Steinberg::int32 numOuts) override;

    // Plumbing FUnknown / VST3 standard.
    OBJ_METHODS(BreathClickProcessor, Steinberg::Vst::AudioEffect)
    DEFINE_INTERFACES
        DEF_INTERFACE(Steinberg::Vst::IAudioProcessor)
    END_DEFINE_INTERFACES(Steinberg::Vst::AudioEffect)
    REFCOUNT_METHODS(Steinberg::Vst::AudioEffect)

private:
    void applyParameterChanges(Steinberg::Vst::IParameterChanges* changes);
    void prepareEngine();
    void releaseEngine();
    void publishStatus();

    double sampleRate_ = 48000.0;
    Steinberg::int32 maxBlockSize_ = 512;
    std::wstring vadModelPath_;
    bool enginePrepared_ = false;
    bool active_ = false;

    AnalysisEngine engine_;

    // --- copia locale dei parametri (scritta dal thread audio) -------------
    std::atomic<bool> bypass_{false};
    std::atomic<bool> directEdit_{true};
    std::atomic<int> mode_{2};
    std::atomic<int> device_{0};
    std::atomic<float> breathThreshold_{0.55f};
    std::atomic<float> clickThreshold_{0.55f};
    std::atomic<float> breathReductionDb_{-18.0f};
    std::atomic<float> clickReductionDb_{-30.0f};
    std::atomic<float> breathSensitivity_{0.5f};
    std::atomic<float> clickSensitivity_{0.5f};
    std::atomic<float> attackMs_{8.0f};
    std::atomic<float> releaseMs_{82.0f};
    std::atomic<float> minBreathMs_{90.0f};
    std::atomic<float> minClickMs_{2.0f};

    // --- stato del thread audio -------------------------------------------
    float currentGain_ = 1.0f;
    std::vector<float> silentBuffer_;
    std::vector<const float*> channelPointers_;
};

} // namespace BreathClick
