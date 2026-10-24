# Handoff corrente — Studio 1.0.0-rc.2

Proseguire da `../STATO_PROGETTO.md` e `STUDIO_V1_PROGRESS.md`, branch
`codex/studio-v1`. RC2 completata da f92bc2b: leggere RC2_PROGRESS.md e RELEASE_VALIDATION.md.
Non ripetere audit o sviluppo conclusi; prossimo passo COLLAUDO_RC2.md.
Comandi aggiornati in `../BUILDING.md`, dipendenze in `DEPENDENCIES.lock.json`.
La cronologia seguente descrive il checkpoint 0.2.1, non lo stato corrente.

# Handoff Codex — BreathClick Studio 0.2.1-beta

Data del handoff: 2026-10-23. Questo documento descrive il progetto **reale**
nel punto in cui e' stato congelato, senza ricostruire la storia delle
conversazioni. Prima di modificare codice leggere anche `AGENTS.md`,
`BUILDING.md`, `docs/ACCEPTANCE_V1.md` e `STATO_PROGETTO.md`.

## 1. Identita' e coordinate

- Progetto: `K:\AI\Auto_Editing\AI_BreathClick`.
- Radice Git effettiva: `K:/AI/Auto_Editing/AI_BreathClick`.
- Branch: `studio-breathclick`.
- Versione applicativa: **0.2.1-beta**.
- Release corrente: `dist/BreathClickStudio_0.2.1-beta.zip`.
- Ultimo hash verificato dello ZIP:
  `295b462d3ef234e9341dd9a7fd7f5c54ffc7cbce1d0f05c3a4c6e246f414884c`.
- Il workspace esterno `K:\AI\Auto_Editing` non e' il repository: contiene
  dati, audio, modelli di training e archivi protetti.
- Il checkpoint Git locale e' l'ultimo commit del branch, creato durante
  questa consegna. `dist/` e' ignorato da Git: il pacchetto va rigenerato,
  non cercato nel checkout.

## 2. Architettura in breve

Flusso principale:

```text
file WAV/MP3/FLAC
  -> readAudio()/probeAudio()                    core/edit/audio_io
  -> AudioBuffer PCM float interlacciato         core/edit/wav_io
  -> AudioDocument                               core/edit/audio_document
  -> OfflineAnalyzer DSP                         core/detect
     (+ Respiro-en ONNX opzionale)               standalone/respiro_onnx
  -> Detection / EditRegion                      core/detect, audio_document
  -> correzione GUI / riconciliazione            editor/
  -> EditPlan / Event                            standalone/studio_engine
  -> applyEditPlan() + TimeMap                   standalone/studio_engine
  -> WAV con metadati o MP3 LAME                 core/edit/wav_io, audio_io
```

Il programma non modifica mai il file originale: il documento e' una copia di
lavoro e l'esportazione scrive un file nuovo, atomico.

## 3. Moduli e responsabilita'

### `core/`

Motore statico `ai_breathclick_core`, indipendente dalla GUI e senza ONNX
incorporato.

- `include/core/dsp`, `src/dsp/` — feature di frame, resampler, rilevatore
  respiri, gate di silenzio, rilevatore click.
- `include/core/detect`, `src/detect/` — `Detection`, `DetectorSettings`,
  `OfflineAnalyzer`, feature di segmento e candidati.
- `include/core/edit`, `src/edit/`:
  - `wav_io` — `AudioBuffer`, WAV multiformato e metadati;
  - `audio_io` — sniffing e decodifica WAV/MP3/FLAC, scrittura MP3 LAME;
  - `region_editor` — `EditSettings`, `RegionOperation`, applicazione
    attenuazioni/cut/halve;
  - `audio_document` — modello di editing, regioni, correzioni, undo/redo,
    riconciliazione, rendering.
- `include/core/model`, `src/model/` — profili modello e JSON regioni.
- `include/core/learning`, `src/learning/` — etichette esplicite, feature,
  raccolta esempi, training del calibratore personale e profilo.
- `include/core/util`, `src/util/` — logger.

`AudioDocument` conserva il buffer di lavoro, `EditRegion`, fade, guadagno,
correzioni e cronologia. La cronologia non salva il buffer intero a ogni
passo: salva i campioni rimossi e le posizioni necessarie.

### `standalone/`

Pipeline completa e applicazione GUI.

- `studio_engine.*` — `Settings`, `Event`, `EditPlan`, `TimeMap`,
  `analyzeFile`, `applyEditPlan`, report, applicazione attenuazioni.
- `respiro_onnx.*` — caricamento dinamico di `onnxruntime.dll`, caricamento
  modello Respiro-en, feature log-mel, inferenza, conversione frame 10 ms.
- `studio_cli.cpp` — `bc_studio_cli`: analyze/process/batch/plan/edit/probe/
  selftest.
- `studio_main.cpp` — ingresso GUI `bc_studio`.
- `studio_project.*` — progetto multi-file `.bcnproj.json`.
- `studio_session.*` — sessione per file `.bcnstudio.json`.
- `studio_dialogs.*`, `studio_batch.*` — dialoghi e batch.
- `reaper_adapter.h` — adapter puro, senza avviare REAPER.

### `editor/`

GUI Win32 condivisa dallo standalone e dall'editor storico.

- `editor_window.*` — menu, comandi, progetto, trasporto, stato, comandi
  regione, learning, impostazioni.
- `editor_project.cpp` — caricamento/analisi/salvataggio/progetto.
- `editor_region_panel.cpp` — pannello contestuale, legenda, follow playhead.
- `waveform_view.*` — waveform, selezione, drag, zoom, playhead, disegno
  regioni selezionate e cache picchi.
- `audio_player.*` — riproduzione waveOut e anteprima audio locale.
- `detection_preview.*` — finestra locale, `AnalysisResult`, confronto
  Prima/Dopo, disegno classificato.
- `detector_settings_store.*` — persistenza impostazioni/preset.
- test PowerShell: `gui_interaction_test.ps1`,
  `detection_settings_test.ps1`, `performance_test.ps1`, oltre ai test
  storici `functional_test.ps1`, `project_test.ps1`, ecc.

### Altri target

- `cli/` — `bc_cli`, utility offline minimale e selftest.
- `tests/` — test C++ del motore, documenti, codec, learning, preset.
- `packaging/` — README, guida, protocollo beta, avvio rapido.
- `scripts/package_studio.ps1` — staging, runtime VC++, ZIP, hash.
- `scripts/verify_release.ps1` — file obbligatori, dipendenze PE, import
  LAME opzionale, GUI con/senza DLL, CLI.
- `models/` — manifest e modello attivo; ONNX non versionato.
- `reaper/` — integrazione congelata, non parte della build.

## 4. Build, toolchain e dipendenze

Toolchain verificata: Windows 10/11 x64, Visual Studio 2022, Windows SDK,
CMake 3.28.6 locale in `tools/cmake-3.28.6-windows-x86_64/bin`.

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick

.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  -S . -B build -G "Visual Studio 17 2022" -A x64

.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  --build build --config Release

.\tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe `
  --test-dir build -C Release --output-on-failure
```

`.\build.ps1 -Test` e' un'alternativa che usa CMake locale o nel PATH.

Dipendenze **non versionate**, da ricreare secondo `BUILDING.md`:

- `third_party/kissfft/` — sorgenti C e header (BSD-3-Clause).
- `third_party/dr_libs/` — header dr_wav/dr_mp3/dr_flac (Unlicense/MIT).
- `third_party/lame/` — encoder MP3 opzionale, LGPL; la DLL viene costruita
  localmente.
- `third_party/onnxruntime/` — `onnxruntime.dll` e header API C; versione
  documentata in `BUILDING.md` (ONNX Runtime 1.31.0 CPU).
- `models/generale/respiro-en-dinamico.onnx` e `.onnx.data` — modello
  Respiro-en MIT; hash nel manifest incluso.
- Python 3.11 con NumPy/SoundFile **solo** per test opzionali; non e' una
  dipendenza del runtime.

Senza `onnxruntime.dll` e modello, l'applicazione resta usabile in DSP; le
modalita' `ai`/`fusion` restituiscono errore controllato.

Nota: `CMakeLists.txt` alla radice dichiara ancora `project(... VERSION
0.2.0)` mentre gli stringhe applicative e il pacchetto sono 0.2.1-beta. E'
un disallineamento di metadati noto, non una funzione mancante.

## 5. Test e packaging

Stato verificato il 2026-10-23:

- Build Release riuscita.
- **26/26 CTest superati** con `ctest --test-dir build -C Release
  --output-on-failure`.
- `scripts/verify_release.ps1` sul pacchetto corrente: **33 file, 33
  dipendenze PE**, GUI con e senza `libmp3lame.dll`, CLI `selftest`.

I 26 test includono:

```text
bc_cli_selftest
editor_smoke / editor_functional / editor_gain / editor_tracce / editor_profili
bc_studio_cli_selftest / bc_studio_session_selftest
bc_studio_pipeline_formats / review_e2e / batch_review / edit_engine
bc_studio_project_gui / workflow / gui_interaction
bc_studio_performance / detection_settings / bulk_events
bc_tests / bc_document_tests / bc_silence_tests / bc_feature_tests
bc_codec_tests / bc_learning_tests / bc_settings_store_tests
bc_project_tests
```

Alcuni test Python/di fixture usano percorsi esterni opzionali e possono
essere saltati se le fixture non sono presenti. Non dichiarare verde un test
saltato.

Packaging:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass `
  -File scripts\package_studio.ps1

powershell -NoProfile -ExecutionPolicy Bypass `
  -File scripts\verify_release.ps1 `
  -ZipPath dist\BreathClickStudio_0.2.1-beta.zip
```

Il pacchetto e' portatile: non richiede build/ o workspace di sviluppo. Il
runtime VC++ viene copiato dal redistributable installato. `libmp3lame.dll`
e' opzionale e caricata dinamicamente solo per esportare MP3.

## 6. Stato della GUI Win32

La GUI `bc_studio` usa `EditorWindow` e i controlli Win32:

- menu File/Progetto/Modifica/Rilevamento/Regione/Apprendimento/Vista/Aiuto;
- barra comandi, elenco file, waveform, pannello contestuale, legenda, status;
- DPI awareness di sistema (`SetProcessDPIAware`), colori espliciti;
- selezione singola/multipla con bordo luminoso, maniglie e stato
  INCLUSO/ESCLUSO;
- drag centro/bordi, regioni manuali, zoom orizzontale/verticale, follow
  playhead, riproduzione, anteprima;
- Undo/Redo con transazioni: un drag e' una sola voce;
- impostazioni con OK/Applica/Annulla/Predefiniti/preset e anteprima locale;
- progetto multi-file, sessioni, recupero automatico, export batch.

Comandi e test principali sono in `editor/editor_window.cpp`,
`editor/waveform_view.cpp`, `editor/gui_interaction_test.ps1`.

## 7. Motore DSP e Respiro-en

- `core` non dipende da ONNX Runtime. Il rilevatore DSP usa feature spettrali
  e temporali, gate armonico, isteresi, durata e pausa.
- `standalone/respiro_onnx.cpp` carica `onnxruntime.dll` con `LoadLibraryEx`,
  risolve il modello accanto all'eseguibile o in `models/generale`, esegue
  feature coerenti col modello Respiro-en e produce probabilita' per frame.
- Modalita' `dsp`, `ai`, `fusion` in `studio_engine.cpp`.
  - `fusion`: eventi DSP e AI vengono confrontati; un candidato solo DSP
    entra solo con probabilita' AI minima (`fusionAiFloor`), altrimenti viene
    registrato come escluso con motivazione.
- Il modello attivo e' `models/generale/respiro-en-dinamico.onnx`:
  input `feature [1,3,128,T]`, output `breath_probability [1,T]`, 16 kHz,
  hop 10 ms, soglia documentata 0.064.
- Gli hash del modello sono in
  `models/generale/manifest_respiro-en.json`.
- Nessun training ONNX avviene nel runtime. Il profilo personale descritto
  sotto e' un calibratore separato.

## 8. EditPlan, TimeMap e operazioni audio

`standalone/studio_engine.h` definisce:

- `Settings` — attenuazione, fade, sensibilità, soglia, detector, threshold
  AI, fusione, crossfade.
- `Event` — coordinate, score, stato editoriale, provenienza, modalita',
  keep fraction, fade, margine, score DSP/AI.
- `EditPlan` — schema 2, sorgente e hash, sample rate/canali, settings,
  eventi, marker, scope.
- `TimeMap` — segmenti originali/editati, `mapOriginal`, `mapEdited`,
  `isRemoved`.
- `applyEditPlan` — valida, pianifica, applica da destra verso sinistra;
  produce `EditResult` con audio, mappa, marker, operazioni e report.
- `writeEditPlanJson`, `writeEditReportJson`, `loadEditPlanJson`.

Regole importanti:

- `enabled`/`approved` sono la decisione editoriale; `classification` e
  `decisionSource` sono provenienza/classificazione; `trainingEligible` e
  `learningLabel` sono separati.
- L'audio originale non viene modificato; l'output va su file atomico.
- Taglia/Dimezza usano la TimeMap; il crossfade overlap-add e' configurabile.
- `bext` TimeReference resta quello originale, non viene rimappato dopo un
  taglio (limite noto).

## 9. WAV, MP3 e FLAC

- Ingresso: **WAV PCM16/PCM24/float, MP3 (dr_mp3), FLAC (dr_flac)**.
  Riconoscimento dal contenuto, non solo estensione.
- Uscita: **stesso formato** per WAV/MP3 (FLAC -> WAV), WAV PCM24 esplicito,
  oppure MP3 LAME CBR 128/192/256/320 / VBR Q0–Q9.
- MP3: ID3v2.4, sample rate/canali/durata, tag comuni; la riesportazione e'
  lossy. Il codec e' opzionale a runtime.
- WAV: preserva `fmt `, `bext`, `JUNK` e altri chunk compatibili; padding
  RIFF e ordine chunk controllati.
- FLAC: solo importazione; non c'e' encoder FLAC.
- `audio_io.cpp` e `wav_io.cpp` sono la fonte per formati e metadati;
  `bc_codec_tests` verifica WAV→MP3→PCM, tag e sniffing.

## 10. Anteprima del rilevamento, cache e limiti

`editor/detection_preview.*`:

- `choosePreviewWindow` sceglie al massimo ~15 s intorno alla vista.
- `analyzeDetectionPreview` estrae solo la finestra mono e chiama
  `OfflineAnalyzer`; non analizza il file intero.
- `DetectionPreviewDelta` confronta proposte prima/dopo con matching
  uno-a-uno; il disegno usa colori distinti:
  - giallo = mantenuto sopra, rosso = rimosso;
  - verde = mantenuto sotto, azzurro = aggiunto.
- La finestra impostazioni mantiene una **cache locale di analisi** (fino a 8
  combinazioni file/finestra/parametri); tornare su una combinazione gia'
  vista non ripete l'analisi. Non e' una cache persistente di probabilita' per
  frame.
- Pulsante **Ascolta anteprima** con `AudioPlayer`: riproduce solo la
  finestra locale, non modifica il progetto.
- I parametri restano temporanei finche' l'utente non preme OK/Applica;
  Annulla non cambia il progetto.
- L'analisi e' sincrona sul thread GUI; non c'e' ancora cancellazione di job
  in background. Questo e' il limite principale dell'anteprima.

## 11. Apprendimento e profilo personale

`core/learning/personal_profile.*`:

- Etichette esplicite: `breath_confirmed`, `false_positive`, `missed_breath`,
  `editorial_exclusion`, nessuna etichetta (non verificato).
- Solo confermati e falsi positivi entrano negli esempi di training; le
  esclusioni editoriali e i non verificati restano fuori.
- Richiede almeno 6 positivi e 6 negativi, provenienti da almeno due
  registrazioni distinte; split train/validazione per file.
- Il profilo e' un calibratore logico su score del detector + feature DSP
  (durata, RMS, zero-crossing, ampiezza media), con soglia calibrata e
  metrica di validazione. Se la validazione non basta, il profilo non viene
  creato.
- Salvataggio in `%APPDATA%\BreathClickStudio\personal_profile.ini`;
  attivazione/disattivazione dal menu Apprendimento.
- **Non allena e non aggiorna i pesi Respiro-en/ONNX.** Il fine-tuning
  completo resta un lavoro futuro separato (Level B) e richiede dataset
  esterno; il runtime normale non richiede Python.
- UI: menu Apprendimento, comandi di etichetta, `Impara dalle correzioni`,
  attiva/disattiva, stato. Test core in `tests/test_learning.cpp`.

## 12. Bug noti e limiti da risolvere

Non sono state introdotte altre funzioni in questa consegna. Restano:

1. `CMakeLists.txt` radice dichiara `VERSION 0.2.0` mentre l'app e' 0.2.1;
   aggiornare i metadati in una futura modifica, non ora.
2. L'anteprima e' locale e sincrona; manca un job worker cancellabile e una
   cache persistente delle probabilita'/feature per frame.
3. Il follow playhead e' implementato e testato a livello di comando/stato;
   non c'e' un test automatico completo con uscita audio reale su questa
   macchina.
4. La prova su una macchina Windows pulita senza Visual Studio non e' stata
   eseguita.
5. Dispositivo audio di uscita non selezionabile: si usa il default Windows.
6. FLAC solo in ingresso; nessun encoder FLAC.
7. MP3 e' lossy e i metadati non trasferibili sono solo documentati.
8. `bext` TimeReference non rimappato dopo Taglia/Dimezza.
9. Fusione AI/DSP sperimentale; nessuna garanzia di qualita' senza collaudo
   sul materiale reale.
10. Il profilo personale e' un calibratore, non training della rete; nessuna
    attivazione automatica e nessun dataset incluso.
11. `third_party/`, ONNX e `dist/` sono fuori Git; un checkout pulito richiede
    dipendenze esterne.
12. Alcuni test Python/fixture dipendono da risorse esterne e possono essere
    saltati.

## 13. Requisiti verificabili per la standalone 1.0

Vedere `docs/ACCEPTANCE_V1.md`. In sintesi:

- build pulita da checkout + dipendenze documentate;
- 26/26 test CTest verdi, nessun test obbligatorio saltato;
- pacchetto estratto avviabile senza build/, con GUI e CLI;
- WAV, MP3 e FLAC in importazione e WAV/MP3 in esportazione;
- selezione/Undo/Redo/regioni manuali/anteprima/impostazioni/apprendimento
  secondo i criteri utente;
- nessuna modifica agli originali, nessun push, nessun avvio REAPER;
- limiti dichiarati e nessuna affermazione non misurata.

## 14. Dipendenze da risorse esterne a `AI_BreathClick`

| Risorsa | Uso | Stato Git | Note |
|---|---|---|---|
| `third_party/kissfft` | FFT | ignorata | sorgenti C, BSD |
| `third_party/dr_libs` | WAV/MP3/FLAC | ignorata | header, Unlicense/MIT |
| `third_party/lame` | export MP3 | ignorata | LGPL; DLL opzionale |
| `third_party/onnxruntime` | AI CPU | ignorata | ONNX Runtime 1.31.0 CPU |
| `models/generale/*.onnx*` | Respiro-en | ignorato | MIT; hash nel manifest |
| `..\python_win` | test opzionali | fuori repo | non runtime |
| fixture audio in `AI_Fiati` | test opzionali | fuori repo | non distribuire |

Non copiare questi file in Git o in `dist/` senza autorizzazione; il
pacchetto `dist/` e' gia' la distribuzione prevista e include runtime e
modello. `BUILDING.md` e' la guida per ricreare un checkout pulito.

## 15. REAPER e dati protetti

- REAPER P1 e' congelato sul branch
  `reaper-p1-congelato-2026-10-21`; `reaper/` e' integrazione congelata.
- Non avviare REAPER, non eseguire `deploy_reaper.ps1`, non modificare
  `materiale_flat`, `AI_Fiati/_lavoro/modello`, annotazioni, dataset o pesi.
- Le prove audio si fanno su copie; gli originali restano intatti.
- Non fare push GitHub senza autorizzazione esplicita.

## 16. Futura suite NL Audio Tools

BreathClick diventera' un modulo della suite. Ora **non** implementare la
suite e non rifattorizzare per prepararla. Componenti gia' riutilizzabili:

- `core/` con DSP, detection, audio I/O, `AudioDocument`, `TimeMap`,
  `EditPlan`, learning/preset store;
- `standalone/studio_engine` e le pipeline CLI/batch;
- formati e report versionati.

Da isolare prima dell'integrazione:

- GUI Win32 e `EditorWindow` (Windows-only, stato globale);
- percorsi `%APPDATA%`, dialoghi Win32, `AudioPlayer` waveOut;
- `onnxruntime.dll`, modello e `third_party` esterni;
- packaging e bootstrap VC++.

Non spostare moduli in questa fase; documentare le dipendenze e mantenere la
build attuale funzionante.

## 17. Primi passi consigliati per Codex

1. Aprire `AGENTS.md`, questo documento, `BUILDING.md`,
   `docs/ACCEPTANCE_V1.md`, `STATO_PROGETTO.md`.
2. `git status` e `git log -1`; leggere il commit di checkpoint.
3. Compilare con i comandi del punto 4.
4. Eseguire `ctest -C Release --output-on-failure` e verificare 26/26.
5. Rigenerare il pacchetto con `scripts/package_studio.ps1` se serve
   distribuire; non committare `dist/`.
6. Scegliere un solo miglioramento per volta tra i limiti del punto 12,
   aggiungere un test e aggiornare `STATO_PROGETTO.md`.
7. Non toccare REAPER, dati protetti o risorse esterne; nessun push.
