# Handoff agenti Linux e macOS — 21/12/2026

Passaggio di consegne per due agenti che lavorano su macchine reali, uno
Linux e uno macOS, per portare e collaudare direttamente il motore e
l'integrazione REAPER. Non e' una guida utente. Stato di partenza: `main`
dopo la release Windows 1.0.9 (commit `c4c7402` o successivi); release, tag
`v1.0.9`, asset GitHub e `index.xml` pubblicato restano invariati salvo
autorizzazione esplicita.

## 1. Cosa esiste gia' su main

| Componente | Stato | Dove |
| --- | --- | --- |
| Motore C++ headless + `bc_studio_cli` | Compila e passa i test headless su Linux, macOS e Windows in CI | `core/`, `standalone/`, `.github/workflows/portable.yml` |
| Modello e ONNX Runtime per i test | Download hash-pinned (wheel ufficiali) per Linux x86_64 e macOS arm64 | `scripts/prepare_ci_runtime.py` |
| Worker REAPER POSIX | Python 3 sola libreria standard, nessuna shell; usato dal bridge quando non Windows | `reaper/bc_job.py`, ramo non-Windows di `reaper/bc_studio_bridge.lua` |
| Pannello Lua | ReaScript; apertura cartelle gia' consapevole di OSX/Linux (`open`, `xdg-open`) | `reaper/` |
| Test adapter/bridge | `test_lua.py` (adapter e JSON, senza DAW) e `test_bridge.py` (audio reale, worker: `bc_job.py` fuori Windows) | `reaper/tests/`, registrati in CTest |
| Documenti | Architettura, API, limiti | `docs/PORTABILITY.md`, `docs/INTEGRATION_API.md`, `docs/TESTING.md` |

## 2. Cosa manca (lavoro dell'agente)

1. **Installer runtime POSIX.** `reaper/bc_runtime.lua` oggi rifiuta i non
   Windows (`assert(reaper.GetOS():match('Win'))`) e lancia
   `powershell.exe bc_runtime.ps1`. Serve un `bc_runtime.py` (o equivalente)
   con lo stesso protocollo di `bc_runtime.ps1`: validare
   `runtime-release.json` (schema 1, versione, `source_commit`, SHA-256),
   accettare solo HTTPS su `github.com/Nicotina4ever/NL-Breath-Click-AI/releases/download/`,
   scaricare lo ZIP nella zona di staging, verificare lo SHA-256, estrarre in
   modo sicuro (niente path assoluti/`..`, limiti numero voci/dimensione),
   verificare `BUILD_INFO.json` e `PACKAGE_MANIFEST.json`, installare in
   `runtime/<versione>/`, eseguire `bin/bc_studio_cli capabilities` e
   scrivere `READY.json` (`schema`, `version`, `source_commit`,
   `archive_sha256`, `files`) e `runtime/install-status.json` con `attempt` e
   `status` (`installing`/`ready`/`failed`). `bc_runtime.lua` va aggiornato
   per usare il nuovo installer fuori Windows.
2. **Pacchetto runtime per piattaforma.** `scripts/package_reaper.py` e
   `scripts/distribution.py` sono Windows: impacchettano
   `bc_studio_cli.exe` + DLL + `Install_REAPER.ps1` e un singolo URL in
   `runtime-release.json`. Serve una variante Linux (`bc_studio_cli`,
   `libonnxruntime.so`) e macOS (Mach-O, `libonnxruntime.dylib`) con
   manifest/URL/SHA dedicati (o schema multi-piattaforma) e le relative
   istruzioni di installazione manuale.
3. **Indice ReaPack.** `scripts/generate_reapack.py` dichiara tutte le voci
   `platform="win64"`: servono le voci per Linux e macOS (verificare i nomi
   di piattaforma accettati dalla versione di ReaPack in uso) e il manifest
   runtime per piattaforma. Finche' l'indice pubblico non le include, su
   Linux/macOS ReaPack non propone il pacchetto.
4. **Harness REAPER nativo POSIX.** `reaper/tests/run_isolated.ps1`,
   `ui_driver.ps1` e `portable_host.ps1` sono PowerShell/Windows; i test Lua
   (`integration.lua`, `ui_harness.lua`, ...) presuppongono `BCS_TEST_*` e il
   runner. `host_ready.py` ha adapter X11/macOS ma non sono collaudati dalla
   CI. Serve un runner equivalente o un collaudo manuale documentato con
   schermate.
5. **GUI standalone.** Oggi e' Win32-only (fuori scope per questi agenti;
   `docs/PORTABILITY.md` indica Qt 6 con matrice di parita' come candidato).

## 3. Regole comuni

- Non modificare `materiale_flat`, `training_data` (dataset/pesi), file o
  pacchetti Windows pubblicati, tag `v1.0.9`, asset GitHub e `index.xml`
  senza autorizzazione esplicita; niente push o riscritture di storia.
- Nessun audio privato o dato utente: solo fixture sintetiche (`bc_cli
  gen-test`, generatori nei test) e copie sotto `build/`.
- REAPER: usare una propria installazione con licenza e un profilo dedicato;
  non distribuire REAPER, non toccare configurazioni professionali; avvii
  serializzati, mai interferire con istanze aperte.
- Lavorare su branch dedicati (`portability/linux`, `portability/macos`),
  commit piccoli e descrittivi; niente segreti nei file o nei log.
- Registrare comandi, output CTest e schermate in `build/` (non committato);
  aggiornare `STATO_PROGETTO.md` e `docs/PORTABILITY.md` con esiti, limiti e
  prossimi passi.

## 4. Preparazione comune

Prerequisiti: CMake >= 3.28, compilatore C++17, Python 3.11 con
`tests/requirements.txt` (`numpy`, `soundfile`, `lupa`), OpenSSL, LAME, git
e connessione per il download degli artefatti pinned.

```bash
python scripts/prepare_ci_runtime.py --output build/ci-runtime
# Linux:  sudo apt-get install -y libssl-dev libmp3lame-dev
# macOS:  brew install lame openssl@3; export OPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"
# (su Linux OPENSSL_ROOT_DIR resta vuoto: i percorsi di sistema bastano)

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DBC_BUILD_EDITOR=OFF -DBC_BUILD_STUDIO=OFF -DBC_BUILD_STUDIO_CLI=ON \
  -DBC_BUILD_TESTS=ON -DBC_BUILD_REAPER_TESTS=ON \
  -DBC_SOURCE_COMMIT="$(git rev-parse HEAD)" \
  -DBC_PYTHON_EXECUTABLE="$(command -v python3)" \
  -DOPENSSL_ROOT_DIR="${OPENSSL_ROOT_DIR:-}" \
  -DBC_ONNX_RUNTIME_FILE="$PWD/build/ci-runtime/$(uname -s | grep -q Linux && echo libonnxruntime.so || echo libonnxruntime.dylib)" \
  -DBC_MODEL_DIR="$PWD/build/ci-runtime/models"

cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Riferimento completo: `.github/workflows/portable.yml` (stessi passi della
CI; test headless attesi: 23 su Linux/macOS, 24 su Windows). Il test
`tests/public_click_audio.py --download` scarica registrazioni pubbliche
hash-pinned: e' opzionale ma utile per il confronto audio reale.

## 5. Agente Linux — checklist

Ambiente di riferimento: Ubuntu 22.04/24.04 x86_64 (o equivalente), REAPER
per Linux x86_64, ReaPack.

1. Eseguire build e CTest headless come sopra: tutti verdi, senza saltare i
   test AI/Fusion (falliscono se mancano runtime/modello).
2. Verificare `bc_reaper_bridge` (fuori Windows usa `reaper/bc_job.py` e
   l'audio sintetico del test; `bc_reaper_portable_worker` e' registrato solo
   su Windows con `BC_PORTABLE_WORKER=1`).
3. Collaudo REAPER con licenza propria e profilo isolato: installare ReaPack
   e importare il repository `index.xml` (oggi pubblica solo `win64`, quindi
   su Linux il pacchetto non compare). Per il collaudo copiare
   `reaper/*.lua` e `reaper/bc_job.py` in
   `<resource>/Scripts/NL Audio Tools/Breath Click Studio/` e avviare
   `BreathClickStudio.lua` come azione. Assicurarsi che `python3` sia nel
   PATH dell'ambiente in cui avvi REAPER: il bridge lancia
   `python3 bc_job.py --request ...`.
4. Selezionare il motore: variabile `NL_AUDIO_ENGINE` o ExtState
   `BreathClickStudio/engine` con il percorso di `build/bin/bc_studio_cli`
   (oppure il dialogo Motore del pannello; accetta file chiamato
   `bc_studio_cli`). Il primo uso ReaPack (`bc_runtime.lua`) resta bloccato
   finche' non si implementa l'installer POSIX.
5. Collaudo pannello su audio sintetico (mai privato): Analizza, anteprima,
   applica, A/B Originale/Elaborato, Silenzia, Audizione, Undo/Redo,
   rianalisi e salvataggio progetto con `BreathClick Media`. Salvare
   schermate e note in `build/`.
6. Implementare: installer runtime POSIX (`bc_runtime.py` + modifica di
   `bc_runtime.lua`), pacchetto REAPER Linux, generazione manifest/indice per
   la piattaforma Linux, eventuale runner/harness POSIX. Aggiungere test per
   il nuovo codice e documentare i limiti.
7. Annotare esiti in `STATO_PROGETTO.md` (sezione "Portabilita' Linux/macOS")
   e `docs/PORTABILITY.md`.

## 6. Agente macOS — checklist

Ambiente di riferimento: macOS 14+ Apple Silicon (arm64), REAPER per macOS,
ReaPack. Nota: `scripts/prepare_ci_runtime.py` supporta solo la wheel
`macosx_14_0_arm64`; per Intel serve un nuovo pin esplicito nel lock/script.

1. `xcode-select --install`, `brew install cmake lame openssl@3`; stessi
   passi di build con `OPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"`.
   CTest headless verdi, senza saltare AI/Fusion.
2. Collaudo REAPER con licenza propria e profilo isolato: stessi passi dei
   punti 3-5 Linux; la resource path e' `~/Library/Application Support/REAPER`.
   Il pannello apre cartelle con `open`.
3. Nota Gatekeeper/quarantine: il binario estratto o scaricato puo' richiedere
   `xattr -dr com.apple.quarantine` o firma ad-hoc; documentare il
   comportamento. Firma/notarizzazione oggi non sono presenti.
4. Automazione GUI: `host_ready.py` su macOS richiede accesso Accessibilita'
   e non e' collaudato in CI; `ui_driver.ps1` non e' portabile. Per il
   collaudo usare un driver nativo o un protocollo manuale documentato con
   schermate.
5. Implementare (o condividere con l'agente Linux): installer runtime POSIX
   `bc_runtime.py`, pacchetto REAPER macOS (`bc_studio_cli` Mach-O,
   `libonnxruntime.dylib`, modello, script), generazione manifest/indice per
   la piattaforma macOS, verifica Apple Silicon/Intel. Aggiungere test e
   documentare i limiti.
6. Annotare esiti in `STATO_PROGETTO.md` e `docs/PORTABILITY.md`.

## 7. Criteri di accettazione

- CTest headless verde sulla piattaforma, inclusi i test AI/Fusion reali.
- Pannello REAPER con motore nativo su audio sintetico: analisi, anteprima,
  applica, A/B, Undo/Redo, rianalisi, salvataggio con `BreathClick Media`.
- Primo uso ReaPack (quando l'indice e il manifest per la piattaforma
  esistono): download HTTPS, verifica SHA-256 e manifest, installazione
  atomica in `runtime/<versione>/`, `READY.json` coerente, nessuno
  standalone installato.
- Nessuna regressione Windows: CI Windows verde, pacchetti 1.0.9 intatti.
- `STATO_PROGETTO.md` e `docs/PORTABILITY.md` aggiornati con comandi,
  risultati, limiti residui e prossimi passi.

## 8. Riferimenti

- `docs/PORTABILITY.md`, `docs/INTEGRATION_API.md`, `docs/TESTING.md`
- `.github/workflows/portable.yml`
- `scripts/prepare_ci_runtime.py`, `scripts/generate_reapack.py`,
  `scripts/package_reaper.py`, `scripts/distribution.py`
- `reaper/bc_runtime.lua`, `reaper/bc_runtime.ps1`, `reaper/bc_job.py`,
  `reaper/bc_studio_bridge.lua`, `reaper/tests/test_bridge.py`
- `docs/REAPER_GUIDE.md` (flusso utente; al momento solo Windows)
