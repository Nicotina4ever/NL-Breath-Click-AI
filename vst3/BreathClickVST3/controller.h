// ============================================================================
//  controller.h — Edit controller VST3
//
//  Rispetto alla versione precedente:
//    * getParamStringByValue converte davvero i valori normalizzati nelle
//      unita' dichiarate (prima l'host mostrava "0.6500 %" invece di "65 %");
//    * setComponentState aggiorna i parametri E notifica la GUI, cosi' i
//      controlli riflettono lo stato salvato nel progetto;
//    * le stringhe dei parametri a scelta sono leggibili (Respiri/Click/...).
// ============================================================================
#pragma once

#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

namespace BreathClick {

class BreathClickController : public Steinberg::Vst::EditControllerEx1 {
public:
    BreathClickController();
    ~BreathClickController() override = default;

    static Steinberg::FUnknown* createInstance(void* context);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;

    Steinberg::tresult PLUGIN_API setComponentState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;

    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) override;

    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID tag,
                                                     Steinberg::Vst::ParamValue value) override;
    Steinberg::tresult PLUGIN_API getParamStringByValue(Steinberg::Vst::ParamID tag,
                                                        Steinberg::Vst::ParamValue valueNormalized,
                                                        Steinberg::Vst::String128 string) override;
    Steinberg::tresult PLUGIN_API getParamValueByString(Steinberg::Vst::ParamID tag,
                                                        Steinberg::Vst::TChar* string,
                                                        Steinberg::Vst::ParamValue& valueNormalized) override;

    OBJ_METHODS(BreathClickController, Steinberg::Vst::EditControllerEx1)
    DEFINE_INTERFACES
        DEF_INTERFACE(Steinberg::Vst::IEditController)
    END_DEFINE_INTERFACES(Steinberg::Vst::EditControllerEx1)
    REFCOUNT_METHODS(Steinberg::Vst::EditControllerEx1)
};

} // namespace BreathClick
