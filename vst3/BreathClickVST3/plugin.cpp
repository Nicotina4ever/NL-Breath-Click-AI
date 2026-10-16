// ============================================================================
//  plugin.cpp — Punto di ingresso del plugin VST3
//
//  Contiene soltanto la factory: processore, controller e GUI vivono in file
//  separati. La versione precedente concentrava 2549 righe in un unico file.
// ============================================================================
#include "public.sdk/source/main/pluginfactory.h"

#include "cids.h"
#include "controller.h"
#include "processor.h"
#include "version.h"

#define kPluginName "BreathClick AI Reducer"
#define kPluginVendor "AI Voice Tools"
#define kPluginVersion FULL_VERSION_STR
#define kPluginCategory kFx

BEGIN_FACTORY_DEF(stringCompanyName, "https://github.com/", "info@nicolalanci.com")

    DEF_CLASS2(INLINE_UID_FROM_FUID(BreathClick::kBreathClickProcessorUID),
               PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               kPluginName,
               Vst::kDistributable,
               Vst::PlugType::kFx,
               kPluginVersion,
               kVstVersionString,
               BreathClick::BreathClickProcessor::createInstance)

    DEF_CLASS2(INLINE_UID_FROM_FUID(BreathClick::kBreathClickControllerUID),
               PClassInfo::kManyInstances,
               kVstComponentControllerClass,
               kPluginName " Controller",
               0,
               "",
               kPluginVersion,
               kVstVersionString,
               BreathClick::BreathClickController::createInstance)

END_FACTORY
