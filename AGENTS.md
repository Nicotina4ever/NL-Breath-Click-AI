# Istruzioni per Codex — BreathClick Studio

Queste regole valgono per chi lavora dentro
`K:\AI\Auto_Editing\AI_BreathClick`. Il progetto **non** e' la radice
`K:\AI\Auto_Editing`: quest'ultima contiene anche dati e archivi esterni.

## 0. Contesto e continuita'

1. `docs/HANDOFF_CODEX.md` — architettura, stato reale, limiti e prossimi passi.
2. `docs/ACCEPTANCE_V1.md` — criteri verificabili della standalone 1.0.
3. `BUILDING.md` — dipendenze esterne e build da checkout pulito.
4. `STATO_PROGETTO.md` — versione, test, pacchetto e checkpoint.

Non ricostruire la storia della conversazione: il codice e i documenti qui
sono la fonte autorevole.
Nelle riprese leggere lo stato corrente e il progresso del traguardo attivo
(REAPER: docs/REAPER_PROGRESS.md; standalone RC2: docs/RC2_PROGRESS.md); non ripetere audit o sviluppo gia' verificati.

## 1. Radice Git e struttura

- Radice Git effettiva: `K:/AI/Auto_Editing/AI_BreathClick`.
- Studio RC2 conservata su `codex/studio-v1`; integrazione corrente su
  `codex/reaper-integration`. Baseline `studio-breathclick` invariata.
- Non inizializzare un secondo repository e non eseguire `git add .` dalla
  radice del workspace.
- `core/` — motore condiviso DSP, rilevamento, audio I/O, editing e learning.
- `standalone/` — pipeline BreathClick Studio, GUI `bc_studio`, CLI
  `bc_studio_cli`, progetto, sessioni, batch e adapter ONNX.
- `editor/` — finestra Win32 condivisa, waveform, pannelli, anteprima,
  impostazioni, player e test GUI.
- `cli/` — utility offline minimale `bc_cli`.
- `tests/` — test C++ del motore, documenti, codec, learning e preset.
- `packaging/` e `scripts/` — documenti utente, packaging e verifica ZIP.
- `models/` — manifest e modello attivo; i file ONNX non sono versionati.
- `reaper/` — integrazione sviluppabile con mock e ambienti isolati.

## 2. Protezioni dei dati e degli ambienti professionali

- Non toccare gli originali audio; i test usano copie sintetiche o fixture
  esterne gia' predisposte. Dataset, annotazioni, pesi, backup e strumenti
  condivisi esterni non vanno riscritti o riordinati durante lo sviluppo.
- REAPER: mock, test e progetti sacrificabili in isolamento sono consentiti.
  Usare una sola portable e un solo profilo condivisi in
  `build/reaper_sandbox/portable`: i run contengono solo fixture, progetti e
  report. Non ricopiare REAPER per ogni probe; serializzare gli avvii con il
  runner `reaper/tests/run_isolated.ps1`.
  Non intervenire sull'installazione professionale, su progetti reali o sulle
  configurazioni audio globali senza autorizzazione esplicita.
- Nessuna operazione distruttiva o pulizia massiva senza autorizzazione.
- Non fare push GitHub senza autorizzazione esplicita.
- Non committare `build/`, `dist/`, `third_party/`, modelli ONNX, WAV,
  dataset, segreti o output utente. `.gitignore` e' deliberatamente
  restrittivo.
- Non usare una sessione `review` dimostrativa come etichetta di training:
  `decision_source = review_harness` e `training_eligible = false` restano
  separati da una conferma umana.

## 3. Build e test

Toolchain verificata: Windows x64, Visual Studio 2022, CMake 3.28.6 locale in
`tools/cmake-3.28.6-windows-x86_64/bin`.

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  -S . -B build -G "Visual Studio 17 2022" -A x64
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  --build build --config Release
.\tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe `
  --test-dir build -C Release --output-on-failure
```

In alternativa `.\build.ps1 -Test` usa CMake locale/PATH. I test Python
richiedono un interprete esterno e sono obbligatori per la release, non per il runtime.
Non dichiarare miglioramenti senza una misura e separare sempre decisione
editoriale, classificazione e training.

## 4. Dipendenze esterne

Il repository Git non contiene `third_party/`, il modello ONNX attivo ne'
`dist/`. Ricreare le dipendenze come descritto in `BUILDING.md`:

- `third_party/kissfft/` — sorgenti C + header + licenza BSD.
- `third_party/dr_libs/` — header dr_mp3/dr_flac; WAV usa il lettore interno.
- `third_party/lame/` — encoder MP3 opzionale (LGPL; sorgenti e offerta).
- `third_party/onnxruntime/` — `onnxruntime.dll` + header API C, runtime MIT.
- `models/generale/respiro-en-dinamico.onnx` e `.onnx.data` — modello
  Respiro-en MIT, hash nel manifest incluso.

Senza modello ONNX il DSP resta usabile; le modalita' AI/fusione richiedono i
file. Non copiare o modificare i dati protetti esterni; documenta il percorso.
Nuove dipendenze sono ammesse con benefici concreti: verificare licenza,
compatibilita', prestazioni e packaging, aggiornando il lock e le istruzioni.
Non sovrascrivere indiscriminatamente le dipendenze locali gia' verificate.

## 5. Stato corrente e regola di consegna

Versione applicativa **1.0.0-rc.2**; ZIP corrente
`dist/BreathClickStudio_1.0.0-rc.2.zip` (hash riportato in
`STATO_PROGETTO.md`). Il checkpoint locale Git e' l'ultimo commit del branch;
`dist/` e' ignorato e va rigenerato con
`scripts/package_studio.ps1`.

Controllare `git status` e riprendere dalle evidenze registrate. Eseguire test
pertinenti durante lo sviluppo e tutti i CTest obbligatori prima del checkpoint
di codice; verificare build pulita e pacchetto per la consegna. Aggiornare
sinteticamente STATO, decisioni significative e changelog; niente dossier o
audit ripetuti senza motivo. Non lasciare file sciolti nella radice.

## 6. Autonomia tecnica e suite NL Audio Tools

BreathClick diventera' un modulo della suite. Sono autorizzati refactoring,
prototipi, benchmark e sostituzioni di implementazioni fragili, oltre a nuove
funzioni che migliorano concretamente il workflow senza compromettere il
traguardo principale. L'architettura esistente non e' intoccabile: progettare
componenti modulari ed espandibili e valorizzare il codice gia' disponibile.
Completare obiettivi organici senza richiedere conferma per normali scelte
reversibili; motivare brevemente i compromessi tecnici. I componenti gia' isolabili sono
`core/` (DSP, detection, audio I/O, learning/preset store) e le pipeline
`standalone/studio_*`; la GUI Win32, i percorsi AppData e le dipendenze
binarie/ONNX dovranno essere isolate prima dell'integrazione. Dettagli in
`docs/HANDOFF_CODEX.md`.

Per la candidate: `BUILDING.md` descrive la build separata e la configurazione
`BC_REQUIRE_RELEASE_TESTS=ON` (34 test sul branch REAPER, inclusi tre adapter test
con Lupa/Lua 5.4; 31 sul checkpoint Studio). Esiti correnti in STATO; non chiamare
1.0 finale una candidate senza i collaudi reali di docs/COLLAUDO_RC.md.
