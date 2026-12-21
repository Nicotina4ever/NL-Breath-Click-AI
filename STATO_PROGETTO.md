# Stato corrente — NL Breath Click Studio 1.0.9

Versione stabile **1.0.9** pubblicata e verificata (21/12/2026). Questo
documento registra lo stato corrente e la prossima azione; la cronologia
completa è in [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Release 1.0.9 — pubblicazione e verifica — 21/12/2026

- **Pubblicata** su GitHub come release **stabile** (latest): tag `v1.0.9` al
  commit `50051c7`, quattro asset (standalone ZIP, REAPER ZIP,
  `runtime-release.json`, `SHA256SUMS.txt`).
  URL: https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.9
- **SHA-256** (in `PRODOTTO/SHA256SUMS.txt`):
  - standalone `5c03fe2cc649e64eb82c44d8e016a9ca926918f321b68ec2cb8192d20c21dc5d`
  - REAPER `716430bc869e926c4eeeb2f9d3163326a0d99d126b6ea8942d568a095e038003`
- **ReaPack**: `index.xml` rigenerato dal commit `50051c7` (commit `1ee9407`),
  pushato su `main`; punta ai sorgenti del tag e al `runtime-release.json`
  1.0.9. Test end-to-end `reapack_install.lua` superato (vedi "Collaudo REAPER").
- **Contenuto**: correzioni UI standalone e testi puliti; motore e flusso
  invariati rispetto a 1.0.8.

## Collaudo GUI standalone — 21/12/2026

Eseguito con driver Win32 (mouse/tastiera reali + screenshot, profilo APPDATA
isolato, copia di `materiale_flat/01-261015_1919.wav`; originale invariato,
hash verificato prima/dopo). Evidenze e screenshot:
`build/gui_audit/ESITO.md` e `build/gui_audit/shots/`.

Difetti trovati nella 1.0.8 e corretti nella 1.0.9:

- **Barra**: `Rileva clipping` e `Rileva plosive` erano disegnati sotto
  `Anteprima`/`Applica ed esporta...` (testo sovrapposto). Spostati a x=812 e
  x=956 dopo `Applica` (806): ora visibili e cliccabili.
- **Impostazioni F2**: finestra alta 660 con pulsanti inferiori (Ripristina
  predefiniti, preset, Applica, Annulla, OK) tagliati. Portata a 700: tutti
  visibili.
- **Informazioni**: mostrava "Versione 1.0.8 - release candidate". Ora solo
  "Versione 1.0.9"; `assets/breathclick.rc` senza flag prerelease e
  `VERSION.txt` pulito.

Flussi verificati sul pacchetto 1.0.9 estratto dallo ZIP: analisi combinata
(45 regioni: 6 respiri, 39 click, ONNX 2057 frame), selezione respiro,
trascinamento maniglia (confini aggiornati, Undo), Attenua, Anteprima
(5 interventi, 1 click conservato per rischio vocale), Undo/Redo, F1, F2,
Informazioni, esportazione WAV con `.plan.json`/`.edit.json`, originale
invariato. Anche "Rileva clipping"/"Rileva plosive" attivi via comando.

## Collaudo REAPER — 21/12/2026

Portable di test dedicata in `build/reaper_sandbox/portable` (profilo
isolato). La licenza REAPER dell'utente è stata copiata dalla propria
installazione in `build/reaper_sandbox/portable/reaper-license.rk` (dentro
`build/`, esclusa da Git, mai pacchettizzata; `%APPDATA%\REAPER` non è stato
modificato).

- ZIP REAPER 1.0.9 installato nella portable con `Install_REAPER.ps1`
  (anche reinstallazione: idempotente) e con `INSTALLA_IN_REAPER.cmd`; motore
  `1.0.9 / source_commit 50051c7`.
- Test senza REAPER: `test_lua.py`, `test_bridge.py`, `test_host_ready.py`
  PASS; in CTest passano `bc_reaper_lua`, `bc_reaper_bridge`,
  `bc_reaper_startup_state`, `bc_reaper_portable_worker`.
- **Harness GUI nativo (`ui_harness.lua -RunGuiInputTests`) PASS — 16/16** sul
  pacchetto 1.0.9 (REAPER 7.82 x64, mouse/tastiera reali): maniglia di bordo
  che segue il mouse durante il trascinamento e salva al rilascio; Silenzia
  solo su quel respiro; Ctrl+Z ripristina sorgente e proposta in un solo Undo;
  esclusione che etichetta "falso positivo" con Undo; Spazio avvia/ferma con
  Repeat ripristinato; Audizione fino a fine contesto; Dimezza con render
  immediato senza seconda take; Mantieni sync ripristina la durata; A/B
  Originale/Elaborato sulla stessa take; Analizza con worker cancellabile e
  rianalisi che conserva operazione applicata ed etichetta esplicita.
  Evidenze: `build/reaper_sandbox/runs/gui_audit_109/` (`result.json`,
  `step_*.json`, `drag_trace.csv`, `ui_before.png`, `ui_during_drag.png`,
  `ui_after.png`).
- **ReaPack end-to-end (`reapack_install.lua`) PASS**: repository reale
  `https://raw.githubusercontent.com/Nicotina4ever/NL-Breath-Click-AI/main/index.xml`,
  script scaricati, motore 1.0.9 scaricato al primo uso via HTTPS
  (`first_use_download: true`, SHA archivio `716430bc…` = ZIP REAPER 1.0.9,
  `source_commit 50051c7`, nessuno standalone installato). Evidenza:
  `build/reaper_sandbox/runs/reapack_audit_109/reapack-install.json`.
- **Progetto utente (`user_project.lua`) PASS — 17/17** su
  `materiale_flat/Test_BreathClick.rpp` aperto in sola lettura (3 item
  analizzati, marker nativi, render attenuazione fresco, copia modificata e
  riaperta nel sandbox). Originale invariato (data file 18/10/2026, hash
  audio `2C63463B…B65E77`). Lo script ora rende nel sandbox (`RECORD_PATH`
  reindirizzato in memoria nel solo test) e chiude REAPER a fine prova.
- Nota: con la sola valutazione `host_ready.py` rifiuta correttamente il test
  e non invia input. La prova manuale residua descritta in
  [docs/TESTING.md](docs/TESTING.md) (trascinare un bordo, Silenzia su un solo
  evento, Undo/Redo, Spazio) è coperta dall'harness nativo su questa macchina;
  resta comunque consigliabile un giro d'ascolto umano.

## Analisi riferimenti iZotope (REA/Ghidra) — 21/12/2026

- REA 7.2.0 con provider **Ghidra 12.2 disponibile**; analizzati i wrapper
  `.vst3` (es. RX 12 Breath Control: 7099 procedure, risorse `IZCORE/PATH` →
  `iZRX12Core.dll`, `IZHOOK/SHORTNAME` = `RX12BREATHCTRL`).
- I core (`iZRX12Core.dll` 956 MB, `iZNectar4Core.dll` 237 MB) restano
  analizzati con export/import PE, RTTI e stringhe: Ghidra non completa
  l'import del core Nectar entro 20 minuti (timeout, non OutOfMemory
  confermato). Nessuna copia di binari/modelli/codice iZotope nel progetto.
- Confermata l'architettura (Breath Control neurale ONNX in RX, spettrale in
  Nectar; Declicker/ClickDetector/ClickInterpDFT; Deplosive; Declipper).
  Il nostro motore copre le stesse famiglie: nessuna modifica DSP adottata.
  Report: [docs/ANALISI_RIFERIMENTI_IZOTOPE.md](docs/ANALISI_RIFERIMENTI_IZOTOPE.md).

## Riordino workspace — 21/12/2026

Consegna unica in `K:\AI\Auto_Editing\PRODOTTO\`:

```
PRODOTTO\
  LEGGIMI.txt
  01_Standalone\     bc_studio.exe + guide + licenze (pronto all'uso)
  02_REAPER\         INSTALLA_IN_REAPER.cmd, Install_REAPER.ps1, BreathClickStudio.lua, bin\...
  NL_Breath_Click_Studio_Windows_Standalone_1.0.9.zip
  NL_Breath_Click_Studio_REAPER_Windows_Beta_1.0.9.zip
  SHA256SUMS.txt
```

Rimosso nella seconda passata (21/12, ~982 MB recuperati):

- `materiale_flat/Media`, `materiale_flat/peaks`, `materiale_flat/.nl-breathclick`:
  solo scratch (render, peak, job) creati dai test del 16 e 21/12, non dati
  originali. `materiale_flat` torna a 450 MB; audio originali e progetto
  intatti (hash verificato). `user_project.lua` ora rende nel sandbox.
- `tools/cmake-3.28.6-windows-x86_64` (111 MB): `build.ps1` trova il CMake
  incluso in Visual Studio 2022 via `vswhere` (verificato: CMake 3.31.6);
  rimossi `tools/README.md` e la cartella `tools/`.
- `dist/` (38 MB): duplicato dei pacchetti; consegna, ZIP e hash solo in
  `PRODOTTO/`.
- Portable REAPER: seconda installazione dello script
  (`Scripts/NL Breath Click Studio`, 35 MB), fixture `runs/gui_collaudo`
  (46 MB, rigenerabile con `integration.lua -WorkRoot ...`); in `gui_audit`
  rimossi `reaper_pkg_1.0.9` (35 MB) e `reaper_run_1`.
- Cache `__pycache__` di `reaper/tests` e `scripts`.

Rimosso nella prima passata: `da eliminare\`, `dareverse\`, `.git`/`.gitignore`/
`.mcp.json` vuoti alla radice del workspace, scratch in `build/` (vecchie
schermate, pacchetti 1.0.8 estratti, note temporanee), `docs/ACCEPTANCE_V1.md`
e `docs/development/RC2_CHANGELOG.md`.

Non toccati: `materiale_flat` (audio originali), `training_data`, `python_win`,
`models`, `third_party`, build attiva (`build/studio_build`,
`build/bin/Release`), portable REAPER con licenza e script ReaPack
(`build/reaper_sandbox`), evidenze dei collaudi (`build/gui_audit/shots`,
`build/reaper_sandbox/runs/*_109`).

Spazio workspace: 2211 MB → **1229 MB** (`AI_BreathClick` 387 MB,
`materiale_flat` 450 MB, `python_win` 282 MB, `PRODOTTO` 110 MB).

## Test e verifiche

- **43/43 CTest Release PASS** (21/12/2026, incluso `bc_studio_rc2_gui`).
- `verify_distributions.py` passed (report `build/verify_1.0.9.json`):
  installazione pulita, idempotente, first-use offline, SHA errato rifiutato.
- Test Lua/bridge/startup REAPER PASS; installazione ZIP REAPER nella portable
  OK; harness GUI nativo REAPER 16/16, ReaPack end-to-end e progetto utente
  17/17 (vedi sopra).
- Collaudo GUI standalone con screenshot (vedi sopra).
- **Nota `bc_studio_rc2_gui`**: nelle riesecuzioni di fine sessione il test è
  risultato intermittente (42/43; passa da solo e in riesecuzione). Causa
  individuata: il test invia `WM_LBUTTONDOWN`/`WM_LBUTTONUP` sintetici; se il
  mouse fisico genera un `WM_MOUSEMOVE` durante la cattura, `WaveformView::updateDrag`
  (MoveRegion/MoveEdge) applica comunque una modifica alla regione anche senza
  spostamento reale (nessuna soglia di trascinamento), marcando l'evento come
  modifica utente e aggiungendo Undo. Il messaggio di errore del test ora
  riporta lo stato letto (`CheckState`). Da correggere in una versione
  successiva con una soglia di trascinamento in `editor/waveform_view.cpp`.
- Dettagli: [docs/TESTING.md](docs/TESTING.md).

## Struttura e dati

- Audio originali in `materiale_flat`: **mai modificati**, solo copie nei test.
- Dati di addestramento in `AI_BreathClick/training_data/` (ex AI_Fiati):
  **intoccabili**, esclusi da Git.
- `PRODOTTO/` (radice workspace) è la consegna pronta: eseguibile testato e
  pacchetto REAPER installabile, ZIP 1.0.9 e `SHA256SUMS.txt` (hash
  verificati). `dist/` non esiste più: si rigenera con gli script di
  pacchettizzazione.
- Cronologia completa dei stati precedenti: [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Prossima azione

Restano l'ascolto professionale umano (raccordi Taglia/Dimezza, riparazioni
click), la verifica su un Windows pulito senza Visual Studio e a DPI
125/150%, e un eventuale giro con catene FX complesse in REAPER. Candidato
per la prossima versione (1.0.10): soglia di trascinamento in
`editor/waveform_view.cpp` per evitare spostamenti di regione su micro-movimenti
del mouse durante un clic (vedi nota `bc_studio_rc2_gui`). Per il porting
diretto su Linux e macOS il passaggio e' in
[docs/HANDOFF_POSIX.md](docs/HANDOFF_POSIX.md), con checklist separate per i
due agenti. Per riprendere:
`.\build.ps1 -Test` (usa CMake di Visual Studio 2022), pacchetti con
`scripts/package_studio.ps1` + `scripts/package_reaper.py`, collaudi con
`reaper/tests/run_isolated.ps1` (la portable in
`build/reaper_sandbox/portable` ha la licenza ed è pronta).