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
inline constexpr COLORREF kWaveform           = RGB(61, 193, 213);  // neon ciano del logo NL
inline constexpr COLORREF kWaveformSoft       = RGB(30, 99, 110);
inline constexpr COLORREF kPreview            = RGB(120, 220, 130); // anteprima applicata (verde chiaro)
inline constexpr COLORREF kGainCurve          = RGB(150, 240, 170);
inline constexpr COLORREF kPlayhead           = RGB(255, 240, 150);

// --- Categorie evento ------------------------------------------------------
inline constexpr COLORREF kBreath             = RGB(240, 176, 62);  // respiro (ambra)
inline constexpr COLORREF kBreathSoft         = RGB(120, 90, 40);
inline constexpr COLORREF kClick              = RGB(238, 88, 88);   // click (rosso)
inline constexpr COLORREF kClickSoft          = RGB(120, 52, 52);
inline constexpr COLORREF kMouthClick         = RGB(231, 21, 118); // schiocco (rosa neon del logo)
inline constexpr COLORREF kMouthClickSoft     = RGB(115, 11, 59);
inline constexpr COLORREF kClipping           = RGB(255, 150, 40); // clipping (arancio acceso)
inline constexpr COLORREF kClippingSoft       = RGB(128, 74, 20);
inline constexpr COLORREF kPlosive            = RGB(255, 210, 60);  // plosiva (giallo)
inline constexpr COLORREF kPlosiveSoft        = RGB(128, 105, 30);
inline constexpr COLORREF kManual             = RGB(171, 131, 198); // intervento manuale (viola del logo)
inline constexpr COLORREF kManualSoft         = RGB(85, 65, 99);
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