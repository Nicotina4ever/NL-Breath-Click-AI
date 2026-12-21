# Stato corrente — NL Breath Click Studio 1.0.9

Versione stabile **1.0.9** pubblicata e verificata (21/12/2026). Questo
documento registra lo stato corrente e la prossima azione; la cronologia
completa è in [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Release 1.0.9 — pubblicazione e verifica — 21/12/2026

- **Pubblicata** su GitHub come release **stabile** (latest): tag `v1.0.9` al
  commit `50051c7`, quattro asset (standalone ZIP, REAPER ZIP,
  `runtime-release.json`, `SHA256SUMS.txt`).
  URL: https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.9
- **SHA-256** (in `dist/SHA256SUMS.txt`):
  - standalone `5c03fe2cc649e64eb82c44d8e016a9ca926918f321b68ec2cb8192d20c21dc5d`
  - REAPER `716430bc869e926c4eeeb2f9d3163326a0d99d126b6ea8942d568a095e038003`
- **ReaPack**: `index.xml` rigenerato dal commit `50051c7` (commit `1ee9407`),
  pushato su `main`; punta ai sorgenti del tag e al `runtime-release.json`
  1.0.9. Il test end-to-end `reapack_install.lua` non è stato rieseguito in
  questa sessione (vedi "Collaudo REAPER").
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

- ZIP REAPER 1.0.9 installato nella portable dedicata con `Install_REAPER.ps1`
  (anche reinstallazione: idempotente) e con `INSTALLA_IN_REAPER.cmd`; motore
  `1.0.9 / source_commit 50051c7`.
- Test senza REAPER: `test_lua.py`, `test_bridge.py`, `test_host_ready.py`
  PASS; in CTest passano `bc_reaper_lua`, `bc_reaper_bridge`,
  `bc_reaper_startup_state`, `bc_reaper_portable_worker`.
- **Harness GUI nativo (`ui_harness.lua -RunGuiInputTests`) NON eseguito**:
  la portable di test REAPER mostra solo il dialogo di valutazione (58 giorni,
  pulsante "Buy Me [4]", nessun "Still Evaluating"); `host_ready.py` rifiuta
  correttamente e non invia input. Serve una licenza o una valutazione attiva
  nella portable (oppure autorizzazione esplicita per usare l'installazione
  REAPER dell'utente). Il processo REAPER avviato dal tentativo è stato chiuso.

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

Rimosso: `da eliminare\` (archivio note superate), `dareverse\` (copie di
lavoro dei VST3; originali in `C:\Program Files\Common Files\VST3\iZotope\`),
`.git`/`.gitignore`/`.mcp.json` vuoti alla radice del workspace, scratch in
`build/` (vecchie schermate, pacchetti 1.0.8 estratti, note di rilascio
temporanee), `docs/ACCEPTANCE_V1.md` e `docs/development/RC2_CHANGELOG.md`.
Non toccati: `materiale_flat`, `training_data`, `python_win`, `models`,
`third_party`, `tools/cmake`, build attiva e portable REAPER.

## Test e verifiche

- **43/43 CTest Release PASS** (21/12/2026, incluso `bc_studio_rc2_gui`).
- `verify_distributions.py` passed (report `build/verify_1.0.9.json`):
  installazione pulita, idempotente, first-use offline, SHA errato rifiutato.
- Test Lua/bridge/startup REAPER PASS; install ZIP REAPER nella portable OK.
- Collaudo GUI standalone con screenshot (vedi sopra); harness GUI nativo
  REAPER da ripetere con licenza attiva.
- Dettagli: [docs/TESTING.md](docs/TESTING.md).

## Struttura e dati

- Audio originali in `materiale_flat`: **mai modificati**, solo copie nei test.
- Dati di addestramento in `AI_BreathClick/training_data/` (ex AI_Fiati):
  **intoccabili**, esclusi da Git.
- `dist/` contiene solo la 1.0.9 (ZIP standalone + REAPER, `runtime-release.json`,
  `SHA256SUMS.txt`).
- `PRODOTTO/` (radice workspace) è la consegna pronta: eseguibile testato e
  pacchetto REAPER installabile.
- Cronologia completa dei stati precedenti: [docs/STORICO_STATO.md](docs/STORICO_STATO.md).

## Prossima azione

Ripetere il collaudo GUI nativo REAPER (`ui_harness.lua -RunGuiInputTests`) e
`reapack_install.lua` con una portable con licenza/valutazione attiva; restano
l'ascolto professionale umano e la verifica su Windows pulito/DPI.