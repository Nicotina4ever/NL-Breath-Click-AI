# Stato corrente — NL Breath Click Studio 1.0.8

Versione stabile **1.0.8** pubblicata e verificata. Questo documento registra
solo lo stato corrente e la prossima azione; la cronologia completa dei
stati precedenti è in [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Release 1.0.8 — pubblicazione e verifica — 17/12/2026

- **Pubblicata** su GitHub come release **stabile** (latest): tag `v1.0.8` al
  commit `6c622cd`, quattro asset (standalone ZIP, REAPER ZIP,
  `runtime-release.json`, `SHA256SUMS.txt`). URL:
  https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.8
- **SHA-256** (in `dist/SHA256SUMS.txt`):
  - standalone `b2307eedd1c9512cb6c696ddbe869f89550ff94be7ae7154d0bb6ab399144c7b`
  - REAPER `937c0756151a4a159fd9763987971f36292945d658d8f5d71d75a5d55117c5aa`
- **ReaPack**: `index.xml` rigenerato dal commit `6c622cd` (commit `4983afa`),
  pushato su `main`. Verifica end-to-end `reapack_install.lua` **PASSED** —
  registry ReaPack reale, script scaricati dal repository, backend first-use
  verificato su HTTPS senza standalone, `source_commit=6c622cd`. La 1.0.8 è
  quindi scaricabile via ReaScript dal repository.
- **Test**: build Release OK, CTest Release **43/43** (il test GUI
  `bc_studio_rc2_gui` è flaky sotto carico di build: fallisce una volta,
  passa al rerun — problema preesistente, non causato dalle modifiche).
  Dipendenze verificate (110 file pinned), `verify_distributions` passed.

## Integrazione dai core iZotope (REA/Ghidra) — decisione registrata

Analisi dei 5 VST3 di riferimento in `dareverse/` (Nectar 4 Breath Control,
RX 12 Breath Control / De-click / De-clip / Mouth De-click) e dei core DSP
esterni (`iZRX12Core.dll`, `iZNectar4Core.dll`, sola lettura, mai copiati):

- Tutti e 5 i VST3 sono **shell PluginHooks** che caricano a runtime un core
  DSP esterno; l'algoritmo non è dentro il `.vst3`. I core sono auto-contenuti
  (DSP + modelli ONNX embedded), nessuna libreria audio esterna.
- **RX Breath Control** usa un modello neurale ONNX (BRNN) per il rilevamento
  respiri; **Nectar** usa un rilevatore spettrale a soglia (FFT/IPPP +
  envelope follower). De-click: predittore + interpolazione DFT. De-clip:
  rilevamento al full scale. De-plosive / Mouth De-click: moduli dedicati.
- **Decisione**: il nostro motore (`core/`) è già allineato a queste tecniche —
  respiri con regressione logistica 14 feature + rete 14→16→1 + `BreathDetector`
  DSP + `respiro_onnx`; click con errore di predizione 2° ordine + `click_repair`
  (riparazione sample-exact) + `detectMouthClicks` + `detectPlosives`; clipping
  con `clip_detector`. Nessun cambio di algoritmo da decompilazione; eventuali
  affinamenti restano guidati da misure (`valuta.py`). I core sono dati
  proprietari iZotope: non li copiamo né li distribuiamo.
- **Unico gap concreto** (riempito in 1.0.8): le classificazioni `plosive` e
  `clipping` non avevano etichette dedicate nella UI. Aggiunte nella standalone
  (`editor_region_panel.cpp`, `waveform_view.cpp`, `theme.h`: colore giallo
  dedicato alle plosive) e nel pannello REAPER (`BreathClickStudio.lua`:
  etichette `Clipping` e `Plosiva` nella lista eventi).

## Unificazione branch — 17/12/2026

`main` (default su GitHub) era fermo a uno stato vecchio (era RC3); il branch
`codex/breath-mouth-rc3` (nome storico di sviluppo, contiene tutta la 1.0.x)
è stato unito in `main` con merge pulito, così il repository pubblico mostra
lo stato reale. I branch locali obsoleti e il branch remoto
`codex/breath-mouth-rc3` sono stati rimossi; resta solo `main` (e il branch
sperimentale `public/portability-ci`). I tag git locali vecchi sono rimossi;
sul GitHub restano le release pubblicate (la corrente è `v1.0.8`).

## Come si usa

- **Standalone**: esegui l'eseguibile, importa un `.wav`, analizza i respiri,
  applica la riduzione (attenuazione/eliminazione/dimezzamento) sulle regioni.
  I marker nativi possono essere spostati; il motore rilegge le posizioni
  correnti dei marker. Anteprima in tempo reale sulla timeline e "Applica ed
  esporta" mostrano il file modificato senza esportare a parte.
- **REAPER**: action `NL_Breath_Click_Studio` apre il pannello. Analisi,
  selezione regioni, applicazione e apprendimento dagli etichette.
  Dettagli: [docs/USER_GUIDE.md](docs/USER_GUIDE.md),
  [docs/REAPER_GUIDE.md](docs/REAPER_GUIDE.md).

## Test e verifiche

- **43/43 CTest Release PASS** (nessuno saltato; `bc_studio_rc2_gui` flaky
  preesistente, passa al rerun).
- Test marker-move standalone: `standalone/tests/test_edit_engine.py` PASS.
- Test REAPER marker-move su audio reale: `reaper/tests/current_regions.lua`
  PASS (harness isolato, opt-in, fuori CTest).
- Test REAPER sul progetto utente `materiale_flat/Test_BreathClick.rpp`:
  `reaper/tests/user_project.lua` PASS (17 check). Il progetto viene aperto
  in sola lettura dal percorso originale (mai copiato/modificato/eliminato).
- Harness GUI REAPER nativo (mouse/tastiera reali): 16/16 PASS.
- Verifica end-to-end ReaPack: `reapack_install.lua` PASS (sotto).
- Dettagli: [docs/TESTING.md](docs/TESTING.md).

## Struttura e dati

- Audio originali in `materiale_flat`: **mai modificati**, solo copie nei test.
- Dati di addestramento in `AI_BreathClick/training_data/` (ex AI_Fiati):
  **intoccabili** (dataset, pesi, rete, annotazioni in `_lavoro/modello`;
  strumenti in `strumenti/`), esclusi da Git.
- Archivio riordino unificato in `K:\AI\Auto_Editing\da eliminare\` (radice,
  canonico) con `INVENTARIO.tsv` e `README.md`.
- `dist/` contiene solo la 1.0.8 (ZIP standalone + REAPER, `runtime-release.json`,
  `SHA256SUMS.txt`); le ZIP vecchie sono rimosse (gitignored, ripubblicabili).
- `build/` contiene solo la build attiva (`studio_build`), `bin/Release`
  (binari correnti sincronizzati), `reaper_sandbox` (portable REAPER dedicato)
  e `test_work/managed` (slot nominativi).
- Cronologia completa dei stati precedenti: [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Prossima azione

Nessuna pulizia ulteriore richiesta. Restano da completare: ascolto
professionale umano e verifica su Windows pulito/DPI. I plugin di riferimento
in `dareverse/` restano non toccati (sola lettura).