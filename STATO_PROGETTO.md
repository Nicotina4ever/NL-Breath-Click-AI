# STATO DEL PROGETTO — BreathClick Studio 0.2.1-beta

## Missione Studio 1.0 — in corso, 2026-10-23

- Branch di lavoro `codex/studio-v1`, creato dal checkpoint verificato
  `86f9bda999375ba4ab34b49ac160e31fdb551234`; `studio-breathclick` invariato.
- Documenti di presa in carico letti integralmente. Working tree iniziale pulito.
- Baseline riprodotta: configure + build Release; 26/26 CTest sul desktop,
  69,23 s, nessun test saltato (log `build/baseline-desktop-ctest.log`).
  Primo tentativo nel sandbox: 20/26, sei test GUI senza accesso alla finestra;
  ripetizione desktop verde. Non confondere questo limite con una regressione.
- ZIP 0.2.1 verificato senza rigenerarlo: hash originale confermato, 33 file e
  33 dipendenze PE, GUI con/senza LAME e selftest CLI realmente eseguiti.
- Dipendenze locali presenti, hash ONNX/dati conformi al manifest; nessun download.
  `dr_wav.h` citato nella guida manca ma WAV usa il lettore interno: correggere docs.
- In corso: worker anteprima cancellabile e cache feature; poi isolamento
  calibrazione/validazione (la baseline sceglie la soglia sulla validazione),
  integrita' workflow e build/pacchetto da checkout separato.
- Non modificati REAPER, registrazioni originali, dataset e modelli di training.
- Nessuna designazione 1.0: restano collaudo su Windows pulito e ascolto umano.
- Primo macro-traguardo completato: anteprima locale asincrona cancellabile,
  cache feature, confronto circoscritto e ascolto Prima/Dopo DSP. Release e
  27/27 CTest desktop passati (72,64 s); 100 cambi GUI 310 ms, 600 regioni
  6,23 ms/ridisegno. Dettagli/prossime azioni: `docs/STUDIO_V1_PROGRESS.md`.
- Ripresa: `8c7a7bd` gia' committato; modifiche successive recuperate, build
  Release e **28/28 CTest desktop** superati in 83,62 s, nessuno saltato.
  Log `build/checkpoint-ctest.log`; `git diff --check` senza errori.
  Checkpoint di calibratore, persistenza atomica e riconciliazione dopo verifica.
  Prossimo: applicare tutte le impostazioni al motore e completare sessioni,
  poi checkout separato, packaging e collaudo RC. Nessuna designazione 1.0.
- Macro-traguardi funzionali completati e verificati: 28/28 CTest desktop
  in 74,86 s (`build/workflow-ctest.log`), incluso motore con impostazioni
  complete, persistenza, audio per regione/gain/fade, Undo/Redo e riconciliazione.
  In corso: build riproducibile, packaging e release candidate distinta.

Documento di handoff per Codex. La fonte completa e' `docs/HANDOFF_CODEX.md`;
i criteri 1.0 sono in `docs/ACCEPTANCE_V1.md`. Aggiornare questo file quando
cambiano build, test, release o stato Git.

## 1. Coordinate

- Progetto: `K:\AI\Auto_Editing\AI_BreathClick`.
- Radice Git effettiva: `K:/AI/Auto_Editing/AI_BreathClick` (verificata con
  `git rev-parse --show-toplevel`).
- Branch: `studio-breathclick`.
- Versione applicativa: **0.2.1-beta**.
- Release candidata: `dist\BreathClickStudio_0.2.1-beta.zip`.
- SHA-256 dello ZIP corrente:
  `295b462d3ef234e9341dd9a7fd7f5c54ffc7cbce1d0f05c3a4c6e246f414884c`.
- `dist/` e' ignorata da Git: il pacchetto va rigenerato con
  `scripts/package_studio.ps1`, non recuperato dal checkout.
- Il checkpoint locale Git e' l'ultimo commit del branch, creato durante la
  consegna Codex. `git log -1` ne riporta l'hash; dopo il commit il working
  tree deve risultare pulito salvo file ignorati.

## 2. Stato verificato

Data verifica: 2026-10-23.

- Build Release: Visual Studio 2022, CMake 3.28.6, Windows x64.
- **26/26 test CTest superati** con:
  `tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe --test-dir build -C Release --output-on-failure`.
- Test GUI reali inclusi: interazione mouse, selezione pixel, Undo/Redo
  atomici, regioni manuali, riconciliazione, impostazioni, anteprima,
  performance 600 eventi.
- Verifica pacchetto con `scripts\verify_release.ps1`:
  **33 file, 33 dipendenze PE**, GUI con e senza `libmp3lame.dll`, CLI
  `selftest`.
- Non e' stata eseguita una prova completa su macchina Windows pulita senza
  Visual Studio; non va dichiarata.
- La build corrente usa le dipendenze esterne presenti nel workspace; un
  checkout Git pulito non contiene `third_party/`, ONNX o `dist/`.

## 3. Cosa c'e' nel progetto

- `core/` — motore condiviso: DSP, feature, rilevamento, WAV/MP3/FLAC I/O,
  `AudioDocument`, regioni, undo/redo, riconciliazione, `EditSettings`,
  learning/preset store.
- `standalone/` — pipeline Studio: `bc_studio` GUI, `bc_studio_cli`, engine,
  Respiro-en ONNX opzionale, progetto/sessioni/batch, report.
- `editor/` — GUI Win32, waveform, pannello contestuale, player, anteprima,
  impostazioni, test PowerShell.
- `cli/` — `bc_cli` minimale e selftest.
- `tests/` — 26 test C++ e test Python opzionali.
- `packaging/`, `scripts/` — documenti utente, ZIP, verifica release.
- `models/` — manifest e modello attivo; i file ONNX sono esterni a Git.
- `reaper/` — integrazione congelata, non compilata e non avviata.

Architettura dettagliata, flusso dati e responsabilita' puntuali:
`docs/HANDOFF_CODEX.md`.

## 4. Comandi essenziali

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick

# Build
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  -S . -B build -G "Visual Studio 17 2022" -A x64
.\tools\cmake-3.28.6-windows-x86_64\bin\cmake.exe `
  --build build --config Release

# Test
.\tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe `
  --test-dir build -C Release --output-on-failure

# Pacchetto e verifica
powershell -NoProfile -ExecutionPolicy Bypass `
  -File scripts\package_studio.ps1
powershell -NoProfile -ExecutionPolicy Bypass `
  -File scripts\verify_release.ps1 `
  -ZipPath dist\BreathClickStudio_0.2.1-beta.zip
```

`.\build.ps1 -Test` e' l'alternativa che usa CMake locale/PATH.
Python e' richiesto solo per test opzionali, mai per il runtime.

## 5. Dipendenze esterne a Git

Il repository esclude deliberatamente:

- `third_party/kissfft/`, `third_party/dr_libs/`, `third_party/lame/`,
  `third_party/onnxruntime/` — sorgenti/binari esterni; istruzioni e licenze
  in `BUILDING.md`, `LICENSES/`, `THIRD_PARTY_NOTICES.md`.
- `models/generale/respiro-en-dinamico.onnx` e `.onnx.data` — modello
  Respiro-en MIT, hash in `models/generale/manifest_respiro-en.json`.
- `dist/` e `build/` — artefatti generati, non versionati.
- Fixture audio reali e Python di training in `..\AI_Fiati`,
  `..\materiale_flat`, `..\python_win` — fuori Git e protetti.

Senza ONNX il DSP resta usabile; AI/fusione richiedono DLL e modello.
Dettagli e hash in `BUILDING.md` e `models/LEGGIMI.md`.

## 6. Stato funzionale sintetico

- WAV PCM16/PCM24/float; MP3 e FLAC in importazione; export WAV o MP3
  (FLAC→WAV). MP3 opzionale via `libmp3lame.dll` caricata dinamicamente.
- Rilevamento DSP CPU e Respiro-en ONNX opzionale; modalita' dsp/ai/fusion.
- GUI con progetto multi-file, sessioni, autosalvataggio, report, batch.
- Selezione visibile, Undo/Redo atomici, regioni manuali complete, follow
  playhead, impostazioni persistenti, anteprima locale con cache e ascolto.
- Riconciliazione delle nuove analisi con correzioni manuali/esclusioni.
- Apprendimento Level A: etichette esplicite, profilo personale calibrato,
  validazione indipendente e rollback. **Nessun aggiornamento dei pesi ONNX.**

## 7. Limiti noti da non nascondere

1. `CMakeLists.txt` radice dichiara `VERSION 0.2.0`; l'app e il pacchetto sono
   0.2.1-beta. Disallineamento di metadati, non funzionale.
2. Anteprima locale **sincrona**: niente job worker cancellabile, nessuna
   cache persistente per frame/probabilita'; cache solo in-memory delle
   combinazioni file/finestra/parametri (max 8).
3. Follow playhead implementato e testato a livello di comando/stato; manca
   una prova automatica completa con uscita audio reale.
4. Nessuna prova su macchina Windows pulita senza Visual Studio.
5. Dispositivo audio di uscita: default Windows, non selezionabile.
6. FLAC solo importazione; nessun encoder FLAC.
7. MP3 lossy; metadati non trasferibili documentati, `bext` TimeReference non
   rimappato dopo Taglia/Dimezza.
8. Fusione AI/DSP sperimentale; serve collaudo su materiale reale.
9. Profilo personale = calibratore, non fine-tuning della rete; richiede
   esempi validati e almeno due registrazioni.
10. Dipendenze `third_party`, ONNX e `dist` non sono in Git.

## 8. Dati protetti / REAPER / GitHub

- Intatti: `materiale_flat/`, `AI_Fiati/_lavoro/modello/`, annotazioni,
  dataset, pesi e configurazioni di sistema.
- REAPER P1 e' congelato sul branch locale
  `reaper-p1-congelato-2026-10-21`; non avviarlo e non modificarlo.
- Nessun push GitHub e' stato eseguito. `origin` e' privato; servono
  autorizzazione esplicita e snapshot pulito.
- Le prove audio si fanno su copie; l'originale non si tocca.

## 9. Prossimi passi per Codex

1. Leggere `AGENTS.md`, `docs/HANDOFF_CODEX.md`,
   `docs/ACCEPTANCE_V1.md`, `BUILDING.md`.
2. Verificare `git status` e `git log -1`; il checkpoint e' l'ultimo commit.
3. Ricompilare ed eseguire i 26 test.
4. Scegliere un solo punto aperto da `docs/ACCEPTANCE_V1.md`, aggiungere un
   test verificabile e aggiornare questo STATO.
5. Non iniziare la suite NL Audio Tools e non rifattorizzare per prepararla.
6. Non fare push, non avviare REAPER, non toccare dati esterni o originali.

## 10. Riferimenti

- `AGENTS.md` — regole operative per Codex.
- `docs/HANDOFF_CODEX.md` — architettura e handoff completo.
- `docs/ACCEPTANCE_V1.md` — criteri di uscita 1.0.
- `BUILDING.md` — dipendenze e build da checkout pulito.
- `docs/RELEASE_0.2.1-beta.md` — changelog della release corrente.
- `packaging/GUIDA_STUDIO.md` — guida utente.
- `packaging/BETA_TEST_PROTOCOL.md` — collaudo beta.
- `THIRD_PARTY_NOTICES.md`, `LICENSES/` — licenze.
