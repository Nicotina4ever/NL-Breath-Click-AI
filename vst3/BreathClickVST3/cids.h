//========================================================================
// Copyright(c) 2026 AI Voice Tools.
//========================================================================

#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace BreathClick {

// Gli FUID restano invariati rispetto alle versioni precedenti: i progetti
// esistenti continuano a riconoscere il plugin dopo l'aggiornamento.
static const Steinberg::FUID kBreathClickProcessorUID(0x15F27206, 0xB54D5497, 0xB25364A2, 0xB1203607);
static const Steinberg::FUID kBreathClickControllerUID(0x15F27207, 0xB54D5497, 0xB25364A2, 0xB1203607);

} // namespace BreathClick
