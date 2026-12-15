// SPDX-License-Identifier: MPL-2.0
// ============================================================================
//  theme.h — Palette NL Breath Click Studio (unica fonte dei colori)
//
//  Identita' viola/magenta su fondo scuro. Tutti i colori dell'editor e dei
//  pannelli derivano da qui: cambiare l'aspetto significa toccare un solo file.
//  I nomi sono semantici (sfondo, waveform, respiro, click, selezione...), non
//  RGB letterali, cosi' il significato resta leggibile nel codice.
// ============================================================================
#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace bc {
namespace theme {

// --- Superfici -------------------------------------------------------------
inline constexpr COLORREF kWindowBackground   = RGB(24, 16, 37);   // fondo finestra NL
inline constexpr COLORREF kBackground         = RGB(26, 30, 36);   // area waveform
inline constexpr COLORREF kLaneBackground     = RGB(32, 37, 44);   // corsie alternate
inline constexpr COLORREF kRulerBackground    = RGB(18, 12, 29);   // righello tempi
inline constexpr COLORREF kGrid               = RGB(48, 54, 63);   // griglia/zero

// --- Testo ------------------------------------------------------------------
inline constexpr COLORREF kText               = RGB(214, 220, 228);
inline constexpr COLORREF kTextDim            = RGB(140, 148, 160);
inline constexpr COLORREF kTextBright         = RGB(225, 232, 240);

// --- Segnali audio ---------------------------------------------------------
inline constexpr COLORREF kWaveform           = RGB(120, 200, 235);
inline constexpr COLORREF kWaveformSoft       = RGB(58, 100, 122);
inline constexpr COLORREF kGainCurve          = RGB(150, 240, 170);
inline constexpr COLORREF kPlayhead           = RGB(255, 240, 150);

// --- Categorie evento ------------------------------------------------------
inline constexpr COLORREF kBreath             = RGB(240, 176, 62);  // respiro (ambra)
inline constexpr COLORREF kBreathSoft         = RGB(120, 90, 40);
inline constexpr COLORREF kClick              = RGB(238, 88, 88);   // click (rosso)
inline constexpr COLORREF kClickSoft          = RGB(120, 52, 52);
inline constexpr COLORREF kMouthClick         = RGB(220, 115, 220); // schiocco (magenta)
inline constexpr COLORREF kMouthClickSoft     = RGB(78, 35, 77);
inline constexpr COLORREF kManual             = RGB(157, 92, 255);  // intervento manuale (viola)
inline constexpr COLORREF kManualSoft         = RGB(55, 25, 88);
inline constexpr COLORREF kApplied            = RGB(86, 196, 112);  // applicato (verde)
inline constexpr COLORREF kAppliedSoft        = RGB(38, 86, 56);
inline constexpr COLORREF kExcluded           = RGB(150, 156, 168); // escluso (grigio)
inline constexpr COLORREF kExcludedSoft       = RGB(58, 62, 70);

// --- Selezione -------------------------------------------------------------
inline constexpr COLORREF kSelection          = RGB(52, 92, 140);
inline constexpr COLORREF kSelectionSingle    = RGB(20, 88, 148);
inline constexpr COLORREF kSelectionSingleSoft= RGB(14, 54, 92);
inline constexpr COLORREF kSelectionEdge      = RGB(110, 220, 255);
inline constexpr COLORREF kSelectionMulti     = RGB(76, 54, 132);
inline constexpr COLORREF kSelectionMultiEdge = RGB(204, 168, 255);
inline constexpr COLORREF kSelectionHandle    = RGB(245, 250, 255);
inline constexpr COLORREF kSelectionHandleText= RGB(10, 16, 22);

// --- Anteprima differenziale (confronto prima/dopo) ------------------------
inline constexpr COLORREF kPreviewKept        = RGB(214, 176, 64);
inline constexpr COLORREF kPreviewRemoved     = RGB(190, 72, 72);
inline constexpr COLORREF kPreviewAfterKept   = RGB(64, 170, 108);
inline constexpr COLORREF kPreviewAdded       = RGB(70, 158, 214);
inline constexpr COLORREF kPreviewWave        = RGB(85, 140, 170);

} // namespace theme
} // namespace bc

#endif