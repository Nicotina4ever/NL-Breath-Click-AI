# Istruzioni per Codex — BreathClick Studio

Queste regole valgono per chi lavora dentro
`K:\AI\Auto_Editing\AI_BreathClick`. Il progetto **non** e' la radice
`K:\AI\Auto_Editing`: quest'ultima contiene anche dati e archivi esterni.

## 0. Da leggere prima di toccare il codice

1. `docs/HANDOFF_CODEX.md` — architettura, stato reale, limiti e prossimi passi.
2. `docs/ACCEPTANCE_V1.md` — criteri verificabili della standalone 1.0.
3. `BUILDING.md` — dipendenze esterne e build da checkout pulito.
4. `STATO_PROGETTO.md` — versione, test, pacchetto e checkpoint.

Non ricostruire la storia della conversazione: il codice e i documenti qui
sono la fonte autorevole.

## 1. Radice Git e struttura

- Radice Git effettiva: `K:/AI/Auto_Editing/AI_BreathClick`.
- Branch di sviluppo: `codex/studio-v1`; baseline `studio-breathclick` invariata.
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
- `reaper/` — integrazione congelata: non compilarla e non avviarla.

## 2. Vincoli assoluti

- Non modificare, spostare o cancellare `AI_Fiati`, `materiale_flat`,
  `da_eliminare`, `python_win`, `patch_correttive`, `_backup`,
  `_github_export` o audio/JSON della radice workspace.
- Non toccare gli originali audio; i test usano copie sintetiche o fixture
  esterne gia' predisposte.
- Non avviare, aggiornare o modificare REAPER. L'integrazione P1 e' congelata.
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
opzionali richiedono un interprete esterno; non sono necessari al runtime.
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

## 5. Stato corrente e regola di consegna

Versione applicativa **1.0.0-rc.1**; ZIP corrente
`dist/BreathClickStudio_1.0.0-rc.1.zip` (hash riportato in
`STATO_PROGETTO.md`). Il checkpoint locale Git e' l'ultimo commit del branch;
`dist/` e' ignorato e va rigenerato con
`scripts/package_studio.ps1`.

Prima di modificare codice: apri i documenti al punto 0, controlla
`git status`, compila e esegui tutti i test. Dopo le modifiche: aggiorna
`STATO_PROGETTO.md`, il changelog/release e il pacchetto; non lasciare file
sciolti nella radice del progetto.

## 6. Futura suite NL Audio Tools

BreathClick diventera' un modulo della suite. Per ora **non** implementare la
suite e non rifattorizzare l'architettura. I componenti gia' isolabili sono
`core/` (DSP, detection, audio I/O, learning/preset store) e le pipeline
`standalone/studio_*`; la GUI Win32, i percorsi AppData e le dipendenze
binarie/ONNX dovranno essere isolate prima dell'integrazione. Dettagli in
`docs/HANDOFF_CODEX.md`.

Per la candidate: `BUILDING.md` descrive la build separata e la configurazione
`BC_REQUIRE_RELEASE_TESTS=ON` (29 test). Esiti correnti in STATO; non chiamare
1.0 finale una candidate senza i collaudi reali di docs/COLLAUDO_RC.md.
