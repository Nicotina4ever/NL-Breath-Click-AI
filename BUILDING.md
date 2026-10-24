# Build riproducibile — BreathClick Studio 1.0.0-rc.2

Windows 10/11 x64, Visual Studio 2022 con C++/Windows SDK, CMake 3.28.6
(verificato). Python con NumPy e SoundFile serve solo al collaudo; il runtime
nativo non lo usa. Per generare fixture MP3 il validatore usa SoundFile 0.14.0
con supporto MPEG_LAYER_III. Nessuna dipendenza viene scaricata automaticamente.

Motore, ONNX, sessioni e progetti sono compilati una sola volta nel target
`BreathClick::StudioEngine`, condiviso da GUI, CLI e test. Archivio e istruzioni
di ripristino del riordino corrente: `docs/RIORDINO_2026-10-24.md`.

Sul branch REAPER i test sono **34**: ai 31 Studio si aggiungono P1 mock,
contratti Lua e bridge nativo. Serve anche Lupa/Lua 5.4 nell'interprete di test;
non e' una dipendenza runtime. `BC_BUILD_REAPER_TESTS=OFF` esclude questi test
per configurazioni parziali, non per il checkpoint di integrazione.
I test GUI richiedono una sessione Windows interattiva e il permesso di
ispezionare/pilotare le finestre dei propri processi. In un contesto ristretto
che non espone gli HWND, un errore dell'harness non prova un difetto della GUI.
Il collaudo REAPER reale usa una sola portable/profilo sotto
`build/reaper_sandbox/portable`; le esecuzioni sono serializzate dal runner
`reaper/tests/run_isolated.ps1`, con soli progetti/media sintetici nei run.
Avvio dell'ambiente preparato: `reaper/Apri_BreathClick_Prova.cmd`.

## Dipendenze esterne fissate

`docs/DEPENDENCIES.lock.json` contiene dimensione e SHA-256 di **111 file**:

- kissfft: sorgenti C/header e licenze, snapshot locale identificato dagli hash;
- dr_mp3 0.7.4 e dr_flac 0.13.4: i due header presenti. WAV usa il lettore interno;
  **dr_wav.h non e' richiesto**;
- LAME 3.100, sorgenti e CMake locale; DLL compilata con la stessa toolchain;
- ONNX Runtime CPU 1.31.0.20261008.6.402979a, DLL x64 e header API C;
- Respiro-en: ONNX e dati esterni con gli hash anche nel manifest modello.

Sorgenti, DLL e modello restano esterni a Git. Recuperarli dalla copia locale
verificata o dal distributore indicato nelle licenze; non sostituire versioni
per far passare la build. Il verificatore si ferma in caso di differenza.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/verify_dependencies.ps1
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DBC_REQUIRE_RELEASE_TESTS=ON -DBC_PYTHON_EXECUTABLE="<python.exe>"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

La configurazione di release richiede CLI, editor, Studio, test e import Python
funzionanti. **31 test** sono registrati; SKIP non equivale a PASS. I test GUI
richiedono il desktop Windows accessibile e sono serializzati. Nel sandbox
senza finestre possono fallire: ripeterli sul desktop, senza inventare esiti.

RC2: `ctest --test-dir build -C Release -R "bc_rc2_tests|bc_studio_rc2_gui" -V`
isola il test numerico degli interventi e quello Win32 (pixel, capture,
multi-selezione, trasporto, persistenza e confronto PCM preview/export).
Il verificatore ZIP ripete anche la nuova suite GUI sui binari estratti.
La suite audio include percorsi Windows oltre MAX_PATH, accenti e caratteri
supplementari, import WAV/MP3/FLAC e codec opzionale. Non serve modificare le
policy Windows: l'app gestisce i percorsi nativi estesi; le CLI ricevono UTF-8.
Il test Fusion usa una fixture vuota a soglia permissiva solo per esercitare
il trasferimento degli score; non ne deriva alcuna misura di accuratezza.

Per i collaudi professionali locali predisporre copie sotto build/validation e
usare `standalone/tests/audit_professional_rc2.py --copies <copie> --bin <binari>`.
Non puntarlo a materiale_flat o AI_Fiati: rifiuta directory protette. Nessuna
fixture privata richiesta dalla suite obbligatoria o distribuita nel pacchetto.

## Checkout o build separati

I test ricevono `BC_TEST_BIN` dalla configurazione e non usano un vecchio
`build/bin/Release`. Le fixture review/batch private sono opzionali: se assenti
vengono generate copie sintetiche. Per forzare il collaudo senza dati privati
impostare `BC_STUDIO_TEST_WORK` a una cartella di test vuota.

Le dipendenze verificate possono essere condivise in sola lettura senza copiarle:

```powershell
cmake -S <checkout> -B <build-separata> -G "Visual Studio 17 2022" -A x64 `
  -DTHIRD_PARTY_DIR="<dipendenze>/third_party" `
  -DBC_MODEL_DIR="<dipendenze>/models/generale" `
  -DBC_PYTHON_EXECUTABLE="<python.exe>" -DBC_REQUIRE_RELEASE_TESTS=ON `
  -DBC_STUDIO_TEST_WORK="<cartella-vuota>"
cmake --build <build-separata> --config Release
ctest --test-dir <build-separata> -C Release --output-on-failure
```

I profili base/esempio_trattato sono versionati. `models/addestrato/pesi.json`
resta privato e non e' necessario ai test. Nessun test deve modificare i dati
in AI_Fiati o materiale_flat. Le prove generano file sotto TEMP isolato.

## Pacchetto portatile

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_studio.ps1 `
  -BuildDirectory "<build-separata>/bin/Release" `
  -DependencyRoot "<dipendenze>" -ModelDirectory "<dipendenze>/models/generale" `
  -SourceCommit "<commit-sorgente-dei-binari>"
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/verify_release.ps1 `
  -ZipPath dist/BreathClickStudio_1.0.0-rc.2.zip `
  -PythonExecutable "<python.exe>" -RunGuiTests
```

Il packager controlla versione PE e impronte delle dipendenze, usa una nuova
cartella di staging e conserva le precedenti candidate in dist/history. Include
solo binari, runtime, modello generale, documenti e licenze. I manifest registrano
hash del contenuto e commit di provenienza. Nessun audio, dataset o profilo privato.
Con binari da un archivio separato passare sempre `-SourceCommit`: il default
e' HEAD del repository che esegue il packager e puo' essere successivo alla build.

La verifica estrae lo ZIP, controlla gli hash e le dipendenze PE (VC++ incluso nel
pacchetto), poi avvia GUI/CLI con PATH limitato a Windows e AppData/TEMP nuovi.
Con il validatore Python esegue workflow su WAV/MP3/FLAC sintetici, anche senza LAME; -RunGuiTests pilota i controlli Win32 del pacchetto.
Gli artefatti di verifica restano disponibili. Non e' una VM Windows pulita.

`STATO_PROGETTO.md` registra gli esiti effettivamente ottenuti. Windows pulito,
DPI/tema e ascolto professionale restano separati dai test automatici.


## REAPER editing diretto (branch integrazione)

La CLI corrente espone `capabilities` con `direct_editing=2`: usare la build
Release corrente, non la CLI della ZIP standalone RC2 conservata. Il worker
riusa modelli e dipendenze canonici; `labels-export`, `profile-train` e
`profile-filter` usano sessioni e calibratore Core della standalone.

Dopo i 34 CTest, il collaudo REAPER reale usa soltanto la portable gia'
predisposta in `build/reaper_sandbox/portable`:

```powershell
.\reaper\tests\run_isolated.ps1 -Script .\reaper\tests\integration.lua
# Il runner stampa il nuovo run con result.json e gui_project.
K:\AI\Auto_Editing\python_win\python.exe reaper/tests/verify_audio.py <run>/result.json
.\reaper\tests\run_isolated.ps1 -Script .\reaper\tests\ui_harness.lua `
  -TestProject <gui_project> -RunGuiInputTests
```

Ogni comando richiede un run vuoto distinto, non una nuova portable. Il test
GUI usa mouse e tastiera reali, aspetta il puntatore libero e interrompe
l'input se viene spostato contemporaneamente. Le catture PrintWindow sono
limitate al pannello del PID di prova. Test ed esempi sintetici non misurano
accuratezza percettiva o qualita' su una sessione professionale.
