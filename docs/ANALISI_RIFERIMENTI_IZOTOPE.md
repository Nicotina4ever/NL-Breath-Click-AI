# Analisi dei riferimenti iZotope (REA/Ghidra) — 21/12/2026

Riferimento tecnico, sola lettura. I plugin installati (`iZotope RX 12`,
`Nectar 4`) non vengono copiati né modificati; nessun loro binario, modello o
codice decompilato entra nel repository o nei pacchetti. L'analisi serve solo
a confrontare l'architettura dei loro moduli DSP con il nostro motore.

## Metodo e strumenti

- REA 7.2.0 (MCP), provider **Ghidra 12.2**; strumenti PE statici REA
  (`inspect_pe_resources`, `inspect_native_exports`, `inspect_pe_imports`).
- Scansione statica locale dei core (stringhe, RTTI MSVC, percorsi di modello)
  con script in `build/izotope_scan/` (scratch, non versionato).
- **Limite riscontrato**: l'import/auto-analisi Ghidra del core
  `iZNectar4Core.dll` (237 MB) non è terminato entro il deadline di 20 minuti
  (`provider_timeout`, evidenza `ev_92e3d17f…`); `iZRX12Core.dll` è 956 MB.
  Ghidra ha invece analizzato senza problemi i 5 wrapper `.vst3` (~2 MB).
  Per i core i fatti vengono da RTTI, stringhe, export/import e risorse PE:
  sono **osservati** (presenza) o **derivati** (architettura), non da
  pseudocodice completo. I nomi di classe e parametro sono evidenza diretta.

## 1. Wrapper VST3 (5 file; copie di lavoro rimosse dopo l'analisi)

Tutti PE32+ x86_64, ~2 MB, esportano solo `GetPluginFactory` e
`PluginHookCallback`. La risorsa `IZCORE/PATH` indica il core caricato a
runtime. Gli originali restano installati in
`C:\Program Files\Common Files\VST3\iZotope\`; la copia locale `dareverse/`
è stata rimossa il 21/12/2026 a riordino completato.

| Wrapper | Risorsa IZCORE/PATH |
| --- | --- |
| Nectar 4 Breath Control.vst3 | `iZNectar4Core.dll` |
| RX 12 Breath Control.vst3 | `iZRX12Core.dll` |
| RX 12 De-click.vst3 | `iZRX12Core.dll` |
| RX 12 De-clip.vst3 | `iZRX12Core.dll` |
| RX 12 Mouth De-click.vst3 | `iZRX12Core.dll` |

Verifica REA su `RX 12 Breath Control.vst3`
(sha256 `742002bf…c7f5b`): 10 segmenti (`.text`, `IPPCODE`, `.rdata`, …),
7099 procedure e 1402 stringhe (Ghidra), 4 risorse tra cui
`IZCORE/PATH` = `iZRX12Core.dll` e `IZHOOK/SHORTNAME` = `RX12BREATHCTRL`.

## 2. Core RX 12 — `iZRX12Core.dll` (955.884.032 byte)

Import solo di sistema, DSP e modelli embedded nel DLL.

**Classi DSP (RTTI):**

- Respiri: `DeBreath@1DSP`, `DeBreathElement@DeBreath@RestorationElements`,
  `AmbiencePreservingDeBreath@DeBreathTwo`,
  `OfflineAmbiencePreservingDeBreath@DeBreathTwo`, `BreathControlDSPSet`,
  `BreathControlMeter`.
- Click: `Declicker@1DSP`, `DeclickerMB@Restoration@DSP`,
  `ClickDetector@DSP` (metodo `Process`), `ClickInterpDFT`,
  `ClickInterpolator`, `Clickometer@DSP` (`DeclickerMBResult`,
  `MouthDeclickResult`).
- Bocca/plosive/clip: `MouthDeclick@1DSP`, `DeMouth@1Shared@DSP`,
  `Deplosive@2DSP`, `DePlosive@1Shared@DSP`, `Declipper@1Shared@DSP`,
  `DeclipperCanopy@1DSP`.

**Modelli embedded (51 stringhe di percorso):**
`models/offline_debreath_exp030_ep29.onnx` (rilevamento respiri; tensori
`band_split_module.layers.*`, `mask.mask.*`), `models/mss-*` (separazione
sorgenti), `models/debleed_*`, `models/css_exp003_ep196.onnx`,
`models/exp040_ep36.onnx`, `models/ozone12_mss4stem_bsrnn_xs_120ms_ep147.onnx`,
ecc. I file `.onnx` non esistono nell'installazione: sono incorporati nel DLL.

**Parametri esposti (stringhe UI):**

- Breath Control: Sensitivity, Threshold (Absolute/Relative), Attack, Release,
  Smoothing, Amount, *Attenuation of detected breaths*, *Breaths Only*,
  BreathGain/BreathLevel, *Breath Reduction Readout*.
- De-click: Sensitivity, Bias, Residual, Widening [ms], Quality, Algorithm,
  Click Margin, Click widening, Click mouthness, *Click Learn* (ambience).
- De-clip: De-clip threshold, Declipper Detection Threshold (anche
  positivo/negativo asimmetrico), Clips Only, limiter, gain.
- De-plosive: modulo dedicato `Deplosive`.

## 3. Core Nectar 4 — `iZNectar4Core.dll` (237.322.240 byte)

REA: 6 export, 30 DLL importate (solo sistema, 763 funzioni, 0 delay-load):
nessuna libreria audio esterna. Nessun percorso `.onnx` (0 stringhe).

**Classi (RTTI):** `BreathControl` (`NectarElements::DSP`), `DeBreath@1DSP`,
`BreathControlView`, `ThresholdSlider@NectarShared`,
`AutoAttackReleaseComputer@DynamicEQ@Shared@DSP`, `FFTImpl`/`FFTPool` con
`UFFTState_Double@IPP` (Intel IPP), `Enveloper`, classificatori TFLite.

Lettura: rilevatore spettrale a soglia con inviluppo (FFT + envelope
follower), distinto dal modello neurale di RX 12; parametri di soglia e
tempi di attacco/rilascio automatici.

## 4. Confronto con il nostro motore

| Funzione iZotope | Nostro equivalente (`core/`, `standalone/engine/`) | Stato |
| --- | --- | --- |
| Breath Control neurale (ONNX mask) | `BreathDetector` DSP + regressione logistica 14 feature + rete 14→16→1 + ONNX Respiro-en; analisi combinata voce | Allineato |
| Soglia assoluta/relativa, Attack/Release, Smoothing | `absoluteSilenceDb`, `minLevelAboveFloorDb`, soglie flatness/armonicità, merge gap e durata minima | Allineato |
| Breaths Only / Clicks only | Toggle indipendenti **Rileva respiri** / **Rileva click** in standalone, REAPER e CLI | Allineato |
| Attenuation + readout | Attenua (dB + fade), Originale/Elaborato, pannello regione | Allineato |
| De-click: predittore + riparazione DFT/interpolazione | `click_detector` (errore di predizione 2° ordine + strettezza), `click_repair` (lineare, Burg LPC predittivo, Auto con verifica di rischio voce, bridging bidirezionale) | Allineato |
| Mouth De-click, band-limited click | `detectMouthClicks`, `detectBandLimitedClicks`, motore mouth-click dedicato | Allineato |
| De-plosive | `detectPlosives` con etichetta/colore dedicati | Allineato |
| De-clip | `clip_detector` (densità al full scale) + etichetta Clipping | Allineato |
| Widening [ms], Click Learn (ambience) | Non esposti come parametri utente | Opzionale, non necessario |

## 5. Decisione

Nessuna modifica DSP è giustificata dai soli nomi/architetture: il nostro
motore copre già le stesse famiglie di algoritmi. Non essendo disponibile il
pseudocodice dei core (Ghidra non completa l'import di DLL da 237–956 MB nel
limite), eventuali affinamenti (es. costanti di tempo attack/release,
allargamento finestra di riparazione) restano **esperimenti da misurare** con
`training_data/strumenti/valuta.py` (miss + falsi positivi separati) prima di
qualsiasi adozione. I gap concreti di interfaccia (etichette `plosive` e
`clipping`) sono già stati chiusi nella 1.0.8.
