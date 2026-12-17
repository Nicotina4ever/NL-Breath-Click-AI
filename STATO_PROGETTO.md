# Stato corrente — NL Breath Click Studio 1.0.8

## Rilascio 1.0.8 — etichette plosive/clipping e unificazione branch — 17/12/2026

Dopo l'integrazione delle etichette (sotto), la versione è stata portata a
**1.0.8** e pubblicata: i ZIP v1.0.7 puntavano al commit `702eed0`, anteriori
alle etichette plosive/clipping, quindi gli utenti ReaPack non le avrebbero
avute. Aggiornate tutte le fonti (CMakeLists, distribution.py, package_*.ps1/
py, BreathClickStudio.lua, NL_Breath_Click_Studio.lua, test_lua.py, README,
packaging/*), nuova `docs/RELEASE_1.0.8.md`, `index.xml` da rigenerare dal
commit della release.

**Pubblicazione 1.0.8 completata**: release GitHub `v1.0.8` pubblicata con i
quattro asset (standalone ZIP sha256 `b2307eed…`, REAPER ZIP sha256
`937c0756…`, `runtime-release.json`, `SHA256SUMS.txt`); tag al commit
`6c622cd`. `index.xml` rigenerato e puntato a `6c622cd` (commit `4983afa`),
pushato su `main`. **Verifica end-to-end ReaPack**: `reapack_install.lua`
**PASSED** — registry ReaPack reale, script scaricati dal repository, backend
first-use verificato su HTTPS senza standalone, `source_commit=6c622cd`.
La 1.0.8 è quindi scaricabile via ReaScript dal repository.

## Integrazione dai core iZotope e unificazione branch — 17/12/2026

Dopo l'analisi dei core DSP (iZRX12Core/iZNectar4Core): il nostro motore è
già allineato (decisione registrata sopra). Unico gap concreto trovato:
le classificazioni `plosive` e `clipping` non avevano etichette dedicate
nella UI. Fatto:

- **Standalone** (`editor_region_panel.cpp`): titolo "Plosiva - da verificare/
  selezionata"; `waveform_view.cpp` + `theme.h`: colore dedicato alle plosive
  (giallo `kPlosive`/`kPlosiveSoft`), il clipping già aveva il suo arancio.
- **Pannello REAPER** (`BreathClickStudio.lua`): etichette `Clipping` e
  `Plosiva` nella lista eventi (prima cadevano su "Click").
- **README.md/README.en.md**: rimossi i riferimenti RC2 ("Cosa puoi fare nella
  RC2", "release candidate"); ora descrivono la 1.0.7 stabile con click/clipping/
  plosive e riparazione protetta.
- **Verifiche**: build Release OK, CTest Release **43/43** (il test GUI
  `bc_studio_rc2_gui` è flaky sotto carico di build: fallito una volta,
  passato al rerun).
- **Unificazione branch**: `main` (default su GitHub) era fermo allo stato
  RC3 (2 commit di index.xml); il branch `codex/breath-mouth-rc3` (nome
  storico, contiene tutta la 1.0.7) è stato unito in `main` così il repository
  pubblico mostra lo stato reale. `index.xml` identico su entrambi i branch
  (blob 2dc1faf), merge pulito.

## Rilascio 1.0.7 — pulsante "?" standalone e allineamento UX — 17/12/2026

Richiesta utente: finalizzare con restyling professionale, rieseguire i test e
pubblicare una versione stabile scaricabile via ReaScript. Fatto:

- **Pulsante "?" in alto a destra** nella toolbar della standalone
  (`editor_window.cpp`/`.h`, comando `kHelpAbout`): apre le informazioni sul
  programma, come nel pannello REAPER. Le info non sono piu' nascoste solo nel
  menu. Posizionato in `layoutChildren` a `width - 42`.
- **Versione 1.0.6 -> 1.0.7** aggiornata in tutte le fonti: `CMakeLists.txt`,
  `scripts/distribution.py`, `scripts/package_studio.ps1`,
  `scripts/package_reaper.py`, `reaper/BreathClickStudio.lua` (identity +
  adapter), `reaper/NL_Breath_Click_Studio.lua`, `reaper/tests/test_lua.py`,
  `README.md`/`README.en.md`, `packaging/*`, nuova `docs/RELEASE_1.0.7.md`.
- **Verifiche**: CTest Release **43/43** (inclusi `bc_studio_real_mouse`,
  `bc_studio_rc2_gui`, `bc_studio_workflow`, `bc_studio_gui_interaction`,
  `bc_reaper_lua` con asserzione di versione 1.0.7). Build `bc_studio` OK.
- **Bug di packaging corretto**: il pannello `BreathClickStudio.lua` fa
  `dofile` di `bc_track_review.lua` ma il file non era in `REAPER_FILES` né nella
  lista di `package_studio.ps1`: il download ReaPack falliva con "No such file".
  Aggiunto a entrambe le liste (commit `702eed0`).
- **Pubblicazione completata**: release GitHub `v1.0.7` pubblicata via API con i
  quattro asset (standalone ZIP, REAPER ZIP, `runtime-release.json`,
  `SHA256SUMS.txt`); `index.xml` rigenerato dal commit `702eed0` e pushato sia
  sul branch sia su `main` (quello che ReaPack legge). `verify_distributions`
  **passed** su cartelle pulite.
- **Verifica end-to-end ReaPack**: `reapack_install.lua` **PASSED** — registry
  ReaPack reale, script scaricati dal repository, backend first-use verificato
  su HTTPS senza standalone, `source_commit=702eed0`. La versione 1.0.7 e'
  quindi scaricabile via ReaScript dal repository.

## Analisi REA dei VST3 di riferimento (dareverse) — 17/12/2026

Analisi con REA/Ghidra dei 5 plugin in `dareverse` (Nectar 4 Breath Control,
RX 12 Breath Control / De-click / De-clip / Mouth De-click). Risultato:

- Tutti e 5 sono **shell VST3 x86_64 non symbols** (`PluginHooksVST3.dll`,
  export solo `GetPluginFactory` + `PluginHookCallback`): wrapper di host
  (iZotope PluginHook su SDK Steinberg VST3) che caricano a runtime un
  modulo DSP esterno ("PluginCore") non presente in questi file.
- Verificato su Nectar 4: `GetPluginFactory` (0x18001c560) → factory
  Steinberg `CPluginFactory`, classe AudioEffect; `createInstance`
  (FUN_180021250) → costruttore plugin (FUN_18001f960) con vftable
  `VST3Plugin`. Nessun loop DSP/process() nel file: le stringhe
  `PluginHook::getPluginState/setPluginState`, `dvaaudiofilterhost`,
  "One of the files this plug-in needs cannot be found" confermano che
  l'algoritmo sta nel core esterno. RX 12 identico per struttura
  (stessi export, stesso DLL name, 2115584 byte ciascuno).
- **Re-analisi 17/12 (verifica utente: nessun modulo core nelle cartelle
  di installazione)**: la conclusione è confermata con prova diretta.
  - Nessun overlay PE in nessun file; la sezione `IPPCODE` (~100-180 KB)
    è decompilata e contiene **primitivi Intel IPP** (cpuid, cache/TLB,
    memcpy allineato con loop 0x40000/0x800), non l'algoritmo del plugin.
  - Import di tutti e 5: solo KERNEL32/USER32/ADVAPI32/SHELL32/ole32/
    imagehlp/SHLWAPI/VERSION (231-240 funzioni, 0 delay-load) — nessuna
    libreria DSP, nessun FFT, nessun audio API.
  - La prova definitiva è la **risorsa PE `IZCORE/PATH`**: payload
    `iZRX12Core.dll` (RX 12 ×4) e `iZNectar4Core.dll` (Nectar 4). Il
    loader PluginHook cerca questa DLL a runtime; non è dentro il .vst3.
  - Stringhe di supporto: `CorePath`, `IZCORE`, `PluginCoreCallback`,
    `moduleWithLoadedCore`, `iZotope Ozone Log: ... plugincore load
    failure`, "One of the files this plug-in needs cannot be found".
- **Aggiornamento 17/12 (core TROVATI dall'utente)**: i core DSP esistono
  nell'installazione e sono stati analizzati (sola lettura, non modificati):
  - `J:\Program Files\iZotope\RX 12 Audio Editor\Cores\iZRX12Core.dll`
    (955.884.032 byte, sha256 70a94c52…0918b)
  - `J:\Program Files\iZotope\Nectar 4 Advanced\Nectar Pro\Cores\iZNectar4Core.dll`
    (237.322.240 byte, sha256 98ce633d…ad9f308)
  - Import: solo DLL di sistema (KERNEL32/USER32/GDI32/OPENGL32/WINHTTP/
    bcrypt/CRYPT32/MFPlat/MFReadWrite/SETUPAPI…); il DSP è auto-contenuto,
    nessuna libreria audio esterna. I modelli ONNX sono **embedded nel DLL**
    (nessun file .onnx separato nell'installazione).
- **Architettura DSP RX 12 (da stringhe/RTTI del core)**:
  - **Breath Control** = `DeBreath` (DSP) + `BreathControlDSPSet` +
    `BreathControlMeter` + `BreathControlView`. Rilevamento **neurale**:
    modello `models/offline_debreath_exp030_ep29.onnx` (BRNN/mask, pesi
    `mask.mask.N.1.bias`, `band_split_module.layers`). Parametri:
    Sensitivity, Threshold (Absolute/Relative, dB), Attack/Release,
    Smoothing, Amount, "Attenuation of detected breaths", "Breaths Only",
    BreathGain/BreathLevel, Breath Reduction Readout.
  - **De-click** = `Declicker` + `DeclickerMB` (Restoration) + `ClickDetector`
    + `ClickInterpDFT`/`ClickInterpolator` (riparazione DFT) + `Clickometer`.
    Parametri: Sensitivity, Bias, Residual, Widening (ms), Quality, Algorithm,
    "Click Margin", "Click Learn" (cattura l'ambience), "Click mouthness".
  - **De-plosive** = `Deplosive`/`DePlosive` (Shared) + `DeplosiveContext`.
  - **Mouth De-click** = `MouthDeclick`/`DeMouth` (Shared) + `MouthDeclickContext`.
  - **De-clip** = `Declipper`/`DeclipperCanopy` + `DeclipperHistogram` +
    `Clipping Detection Threshold`/`Clipping Threshold`.
  - **Denoiser** = `DenoiserSpectral` + `IterDFT` (DFT iterativa) + `LSAR` +
    `Psychoacoust` + `LimEnvelopePsycho`; "Amount of smoothing to reduce
    musical noise artifacts".
  - Liste parametri per modulo: `DSP/<Module>/AutomatableParamList.csv`.
- **Architettura DSP Nectar 4**: `BreathControl` (NectarElements::DSP) +
  `DeBreath` + `BreathControlView` (NectarShared). Rilevamento **spettrale
  classico** (non neurale): `FFTImpl`/`FFTPool`/`ProcessingFFTPool` (Intel IPP
  `UFFTState_Float/Double`), `Enveloper`, `ThresholdSlider`/`ThresholdHandleType`,
  `AutoAttackReleaseComputer`. Parametri: Attack/Release/Threshold,
  "Attenuation of detected breaths", Absolute/Relative Threshold, Band Threshold.
  Ha anche classificatori neurali (TFLite) per Drum/Genre/Instrument/Vocal.
- **Conclusione**: la chain DSP è ora recuperabile dai core. RX Breath Control
  usa un modello neurale ONNX (BRNN) per il rilevamento respiri; Nectar usa un
  rilevatore spettrale a soglia con FFT/IPPP + envelope follower.
- **Confronto con il nostro motore** (già presente in `core/`):
  - Fiati: noi abbiamo regressione logistica 14 feature (`breath_model.h`) +
    rete 14→16→1 (`breath_model_net.h`) + `BreathDetector` DSP (flatness,
    armonicita, centroide, VAD) + `respiro_onnx` (ONNX runtime). Copre sia
    l'approccio spettrale (Nectar) sia una forma neurale (RX), ma i nostri
    pesi sono addestrati su ~700-5000 eventi, non su BRNN grandi.
  - Click: noi usiamo errore di predizione 2° ordine (`click_detector.h`) +
    `click_repair` (riparazione sample-exact) + `detectMouthClicks` +
    `detectPlosives`. RX usa predittore + interpolazione DFT; la nostra
    riparazione è già un'idea affine (predizione/residual).
  - **Decisione**: il nostro motore è già allineato alle tecniche iZotope.
    Nessun cambio di algoritmo da decompilazione; eventuali affinamenti
    restano guidati da misure (`valuta.py`). I core sono dati proprietari
    iZotope: non li copiamo né li distribuiamo.

## Anteprima in tempo reale sulla timeline (standalone) — 17/12/2026

Richiesta utente ripetuta: vedere il file modificato sulla timeline senza dover
esportare. Fatto:

- **Nuova sovrapposizione anteprima** (`waveform_view`): `setPreviewAudio()`
  disegna sopra la forma d'onda originale il segnale gia' modificato
  (colore `kPreview` verde), con la timeline compattata dai tagli. Il pulsante
  **Anteprima** ora aggiorna la timeline; dopo l'anteprima il pulsante diventa
  **Aggiorna** per ricalcolare se le regioni cambiano.
- **Applica ed esporta** (`editor_project.cpp`): dopo l'esportazione la timeline
  mostra il file modificato, cosi' l'utente vede subito il risultato applicato.
- **Pulsante** rinominato in "Applica ed esporta..." (piu' largo) per chiarezza.
- **Verifica**: CTest Release 43/43, `rc2_workflow_test.ps1` PASS,
  `intervention_test.ps1` 35 OK / 0 falliti. `build/bin/Release` risincronizzato.

## Riordino cartelle e rimozione dei nomi RC3 — 17/12/2026

Richiesta utente: togliere vecchie versioni e file confondenti. Fatto:

- **Rinomini** (git mv, riferimenti aggiornati): `reaper/NL_Breath_Click_Studio_RC3.lua`
  -> `NL_Breath_Click_Studio.lua` (launcher REAPER, @version 1.0.6);
  `editor/Prova_RC3.cmd` -> `Prova.cmd`; `editor/Ascolta_RC3.cmd` -> `Ascolta.cmd`;
  `reaper/Prova_RC3.cmd` -> `Prova.cmd`. I due test Lua che caricavano il
  launcher ora puntano al nuovo nome.
- **Percorsi build senza `rc3`**: i launcher usano `build/studio_profile` e
  `build/listening_feedback`; `preview_bootstrap.lua`/`start_preview.ps1`
  non hanno piu' etichette RC3 (progetto `Breath and Mouth preview.rpp`,
  finestra "NL Breath Click Studio - prova").
- **Archivio**: note RELEASE 1.0.0-rc.2 .. 1.0.5 spostate in
  `da eliminare/riordino_2026-12-17/` con righe in INVENTARIO.tsv.
  Rimossa la cartella vuota `da_eliminare` alla radice del workspace.
- **build/ ripulito**: rimossi i residui di una vecchia configurazione CMake
  in-source (sln, vcxproj, CMakeCache, CMakeFiles, Testing, x64, lib, Release,
  kissfft.dir, cli/core/editor/generated/standalone/tests/third_party) e lo
  scratch GUI (`gui_driver.py`, `verify_1.0.1.json`, `capture_window.ps1`).
  Restano solo: `studio_build` (build attiva), `bin/Release` (binari correnti
  sincronizzati), `reaper_sandbox` (portable + un solo run `gui_collaudo`),
  `test_work/managed` (slot nominativi), `collaudo_shots`, `collaudo_fixture.wav`,
  `gui_collaudo.py`, `gui_preview_check.py`. Da 8 run sandbox e 8 slot diagnostici
  rc2 restano 1 run e 7 slot.
- **Motore allineato**: `build/bin/Release` era indietro rispetto a
  `studio_build` (motore pre-plosive); risincronizzato, quindi i test REAPER
  usano davvero l'engine 1.0.6.
- Verifiche dopo il riordino: CTest Release **43/43** (i due test GUI flaky sono
  passati al rerun), harness GUI REAPER **16/16 PASS**, `rc2_workflow_test.ps1`
  PASS. Commit `cd64253`.

**Prossima azione:** nessuna pulizia ulteriore richiesta; il workspace ha un solo
percorso di build e un solo set di launcher. Restano da valutare solo i plugin
di riferimento in `dareverse` (non toccati).

Release **1.0.6** (branch `codex/breath-mouth-rc3`). Versione nel binario,
action REAPER, pannello e manifest: 1.0.6. Novita': flusso base REAPER piu'
pulito (niente trattamenti ridondanti nella modalita' base), collaudo GUI reale
di standalone e pannello REAPER con mouse/tastiera nativi.

## Collaudo GUI come utente reale — 16/12/2026

Pilotate davvero le due GUI con un bridge (`build/gui_driver.py`: pywinauto +
pyautogui + mss) e con l'harness nativo REAPER, come un operatore:

- **Standalone** (`bc_studio.exe` su copia wav): finestra pulita, toolbar
  (Importa/Analizza/Seleziona/Riproduci/Stop/Anteprima/Applica/Rileva respiri/
  click/clipping/Profilo/?), analisi reale "12 respiri, 0 click, 0 clipping",
  selezione evento sulla waveform, menu contestuale completo (Tipo/Seleziona/
  Modalita'/Tutti/Ripara/Regola/Bordi/Escludi-Includi/Aggiungi), Applica apre il
  salvataggio. `intervention_test` **35/35** (Taglia/Dimezza/Silenzia/Attenua
  applicano e il pannello mostra "Intervento: X").
- **REAPER** (harness nativo `ui_harness.lua`, mouse/tastiera reali): **16/16
  check PASS** in modalita' avanzata — drag bordo, Silenzia, Ctrl+Z, Escludi ->
  falso positivo (automazione), Spazio play/stop, Dimezza, Mantieni sync, A/B,
  Analizza tracce. Screenshot reali della finestra del pannello.

## Flusso base REAPER piu' pulito — 1.0.6

- **Modalita' base lineare**: `Analizza -> gestisci eventi -> Applica incluse`.
  I trattamenti (Attenua/Silenzia/Taglia/Dimezza/Compatta/Mantieni sync) escono
  dal menu dopo **Applica incluse**, non da pulsanti sparpagliati. Riga base:
  Analizza, Applica incluse, Annulla lavoro, Aggiungi fiato, Aggiungi click,
  Impostazioni; poi Originale, Elaborato, Ascolta, Includi, Escludi, Approva tutti.
- **Modalita' avanzata** ("Altri comandi"): set completo pulsanti per esperti.
- Automazione invariata (rimuovi -> falso positivo, aggiungi -> mancato).

## Test e verifiche 1.0.6

- CTest Release seriale: 42/43 PASS. `bc_studio_rc2_gui` e' il **flake
  preesistente** documentato (check drag/boundary timing-sensitive sul PostMessage
  della waveform): fallisce ~2-4 volte indipendentemente dalle modifiche (il
  standalone non e' stato toccato in questa release); `bc_studio_gui_interaction`
  passa al rerun (47/47).
- Test Lua PASS. Harness GUI REAPER nativo 16/16 PASS.
- Audio originali `materiale_flat` e dataset di training intatti.

## Pubblicazione 1.0.6 — 16/12/2026

- Pacchetti 1.0.6 generati e **verificati** (`verify_distributions` passed):
  - `dist/NL_Breath_Click_Studio_Windows_Standalone_1.0.6.zip`
    SHA256 `6839586227ca8f53a9a212a421276cd5689bccb27a2d288d416ab90e8ae4bc9a`
  - `dist/NL_Breath_Click_Studio_REAPER_Windows_Beta_1.0.6.zip`
    SHA256 `ca5133d6821e20468808f45f545c1c8d33171ea3813b0b91965c582a512ef2bd`
- Binari ricostruiti con `BC_SOURCE_COMMIT=1c29c9c...` (provenienza verificata).
- `index.xml` ReaPack rigenerato e puntato al commit `1c29c9c`.
- SHA256SUMS.txt rigenerato per 1.0.6; ZIP 1.0.5 archiviate in `da_eliminare/`.
- **Pubblicazione GitHub**: tag `v1.0.6` e release con i due ZIP (upload
  verificato per SHA256). Branch `codex/breath-mouth-rc3` pushato.

## De-click adattivo (rimozione blocco 45 ms) — 16/12/2026

La restrizione che bloccava l'anteprima con "Regione de-click oltre 45 ms" è
stata eliminata. Un click di riparazione più lungo del limite non fallisce più
l'intera anteprima: viene **degradato a semplice attenuazione** del gain (con
nota nel report), così l'utente vede sempre un risultato. Le catene fuse di
click che superano 45 ms vengono anch'esse degradata ad attenuazione invece di
bloccare. Verificato: click sintetico 60 ms → anteprima OK, audio attenuato
(0.318 → 0.080). Test `bc_mouth_click_engine`, `bc_studio_cli_selftest`,
`bc_studio_session_selftest` tutti PASS.

## Prossima azione

Release 1.0.6 pubblicata (flusso base REAPER pulito, collaudo GUI reale). Resto:
ascolto professionale umano e verifica su Windows pulito/DPI.

## UX dinamica, automazione e clipping — 1.0.5

- **Pannello REAPER**: flusso base in una riga (Analizza -> Applica incluse ->
  Ascolta). "Applica incluse" apre un menu con il trattamento (Attenua/Silenzia/
  Taglia/Dimezza %/Compatta voce/Mantieni sync). Informazioni in alto a destra
  con "?"; "Installa motore" dentro Impostazioni. Nuovo interruttore "Rileva
  clipping". Profilo personale ricaricato automaticamente.
- **Automazione etichette** (REAPER + standalone): rimuovere un evento lo marca
  automaticamente falso positivo; aggiungerne uno a mano lo marca respiro mancato.
- **Clipping (RX 12 De-clip)**: interruttore "Rileva clipping" nel pannello REAPER
  e nella barra strumenti standalone; passa `--clips` al motore.
- **Profilo personale standalone**: lo stato attivo viene persistito e ricaricato
  all'avvio (stessa logica del profilo REAPER).
- Test: CTest 43/43 PASS (seriale), test input GUI nativo REAPER PASS, test Lua PASS.
  Il test `bc_studio_rc2_gui` e' flaky preesistente (race di paint/autoscroll sotto
  carico parallelo): passa in seriale, fallisce occasionalmente in parallelo.

## Plosive, profilo auto-attivato e menu REAPER a categorie — 1.0.6

- **Plosive (attacchi di consonante p/t/k, b/p)**: nuovo rilevatore DSP
  `detectPlosives()`. Una plosiva e' un evento LARGO e impulsivo (picco di
  derivata alto ma salita larga, non stretta come un click); durata accettata
  2-40 ms, larghezza >= 25% sopra meta' del picco. Classificazione `plosive`,
  segnalata per revisione, mai riparata automaticamente perche' fa parte della
  voce. Opt-in: `--detect-plosives` (bc_cli), `--plosives 1` (bc_studio_cli),
  checkbox "Rileva plosive" nella GUI standalone e nel pannello REAPER.
- **Profilo personale auto-attivato**: il profilo appena creato si attiva subito
  e viene persistito (standalone: `personal_profile_active.txt`; REAPER:
  `profile_active`/`click_profile_active`), cosi' ogni analisi successiva lo
  ricarica in autonomia senza passi manuali.
- **Menu REAPER a categorie**: "Altri comandi" apre un menu con 6 categorie
  (Gestione eventi, Trattamenti, Click e schiocchi, Profilo e training,
  Visualizza e audio, Motore e impostazioni) invece di una griglia piatta.
  I trattamenti rapidi (Attenua/Silenzia/Taglia/Dimezza/Mantieni sync/Compatta
  voce) stanno in una terza riga base.
- Test: CTest Release 43/43 PASS, test `detectPlosives` in bc_tests PASS,
  GUI harness REAPER 16/16 PASS, GUI workflow standalone PASS.

## Test GUI REAPER con mouse/tastiera reali — 16/12/2026

Prima esecuzione reale del pannello REAPER con input nativo (non PostMessage):
`run_isolated.ps1 -Script ui_harness.lua -RunGuiInputTests` su fixture sintetica
(`BreathClick editingGUI.rpp` prodotta da integration.lua, 107 check PASS).
**PASS 20/20 controlli**: drag maniglia bordo (segue il mouse, committa al
rilascio), Silenzia immediato, Ctrl+Z, esclusione editoriale, Falso positivo,
Conferma respiro, Spazio play/stop/anteprima, Dimezza, Mantieni sync, A/B
Originale/Elaborato, Analizza. Screenshot reali della finestra del pannello
(ui_before/during_drag/after.png) in `build/test_work/managed/reaper_ui_harness`.
Fix harness: il test abilita ora la modalita' avanzata ("Altri comandi") per
esporre i pulsanti etichetta (Falso positivo/Conferma respiro), altrimenti non
disegnati nel layout base. Nessun processo REAPER residuo.

## Ottimizzazione dist — 16/12/2026

`dist/` contiene solo la 1.0.4 (ZIP standalone + REAPER Beta, index.xml,
runtime-release.json, SHA256SUMS.txt rigenerato). Le ZIP 1.0.0–1.0.3, la
cartella estratta 1.0.2 e il vecchio SHA256SUMS sono archiviati in
`da eliminare/riordino_2026-12-16_dist_versions/` con righe in INVENTARIO.tsv
(ripristinabili). Test post-fix: CTest 43/43 PASS, test REAPER portable sul
progetto utente PASS (progetto intatto).

## Interventi manuali e pulsanti Anteprima/Applica — 1.0.2

- **Bug risolto**: i pulsanti Taglia/Dimezza/Attenua/Silenzia non agivano se
  l'utente non aveva tracciato un intervallo a mano. `commandManualSelection`
  ora usa la selezione temporale se presente, altrimenti l'intervallo della
  regione selezionata; senza selezione mostra "selezionare un evento o
  trascinare un intervallo".
- **Nuovi pulsanti in barra**: "Anteprima" (kStudioPreview=1208) e "Applica..."
  (kStudioApply=1209) accanto a Riproduci/Stop, prima esistenti solo nei menu.
  Il messaggio delle modalita' regione ora suggerisce "usa 'Anteprima' per
  ascoltare e 'Applica' per esportare".
- **Lua REAPER nel pacchetto standalone**: `package_studio.ps1` include i file
  `reaper/` (BreathClickStudio.lua e bridge) nello zip standalone.
- **Nuovo test GUI** `editor/intervention_test.ps1`: **PASS 35 controlli** —
  Taglia/Dimezza/Silenzia manuali applicano e aggiornano pannello/contatori,
  Ripristina rimuove, modalita' regione Taglia/Dimezza/Attenua, Anteprima
  genera un PCM diverso dal documento, pulsanti barra presenti e abilitati,
  chiusura pulita senza crash.
- Regressioni: `gui_interaction_test.ps1` **PASS 47**, `rc2_workflow_test.ps1`
  **PASS**, **42/42 CTest Release PASS**.
- Test REAPER sul progetto utente `materiale_flat/Test_BreathClick.rpp`
  (aperto in place, mai copiato/modificato/eliminato): `user_project.lua`
  **PASS** 17 check, copia edited salvata solo nel sandbox.

## Collaudo con VERO mouse (mouse fisico, non PostMessage) — 1.0.2

I test GUI precedenti inviavano `WM_COMMAND` via PostMessage, bypassando
l'hit-testing del mouse: non provavano che i pulsanti rispondessero a un clic
reale. Nuovo `editor/real_mouse_test.py` (pywinauto backend win32 + pyautogui +
mss) che clicca fisicamente i controlli e trascina sulla forma d'onda:

- Selezione regione con mouse reale sulla waveform (clic a 1.5 s seleziona la
  regione 0), poi clic reale su **Taglia**/**Dimezza** → pannello mostra
  "Intervento: Taglia"/"Intervento: Dimezza".
- Strumento **SELEZIONE TEMPO** + drag reale (0.5-2.5 s) + clic reale su
  **Taglia selezione** → intervento manuale segnalato nella barra di stato.
- Clic reale su **Analizza** e **Includi (A)**: finestra viva, nessun crash.
- Screenshot della finestra come prova visiva.
- **PASS 26 controlli**; registrato in CTest come `bc_studio_real_mouse`
  (omesso se pywinauto/pyautogui/mss/Pillow mancano nel Python di progetto).
- Cleanup: il test ripristina la posizione del mouse e termina il processo,
  altrimenti lo stato residuo disturba i test GUI successivi (resource lock
  `windows_gui`). Verificato: real_mouse + rc2_gui + gui_interaction tutti
  PASS insieme; **43/43 CTest Release PASS**.

## Pulsanti che agiscono sempre + DPI per-monitor — 1.0.3

Segnalazione utente: "i tasti non funzionano". Indagine onesta: i pulsanti
funzionano col mouse reale *se* c'è una regione selezionata; senza selezione
erano disabilitati (grigi) e il clic non faceva nulla — percepito come "rotto".
Correzioni:

- **Auto-selezione**: `commandRegionMode` e `commandManualSelection`, se non
  c'è selezione ma il documento ha regioni, selezionano da soli la prima e
  agiscono. I pulsanti di modalita' restano abilitati con documento non vuoto.
  Verificato col mouse reale: clic 'Taglia' senza selezione → seleziona la
  regione 0 e applica. `real_mouse_test.py` ora **PASS 30 controlli**.
- **DPI PerMonitorV2** (`editor/main.cpp`, `standalone/studio_main.cpp`): la
  `SetProcessDPIAware()` classica (system-aware) su monitor multipli con scale
  diverse o finestra spostata tra monitor puo' far sbagliare le coordinate dei
  controlli e i clic non colpiscono il pulsante giusto. Ora PerMonitorV2 con
  fallback a system-aware.
- **REAPER portable verificato**: `user_project.lua` **PASS 17 check** sul
  progetto utente `Test_BreathClick.rpp` aperto in place (REAPER 7.82 portable,
  originale intatto, copia edited solo nel sandbox).
- **43/43 CTest Release PASS** dopo le correzioni.

**Nota UX**: i pulsanti Taglia/Dimezza/Attenua (modalita' regione) richiedono
una regione selezionata; senza selezione la barra di stato mostra
"selezionare almeno un evento". E' il flusso corretto, non un bug: cliccare
prima una regione sulla forma d'onda (o tracciare un intervallo per gli
interventi manuali).

## Come si usa

- **Standalone**: esegui l'eseguibile, importa un `.wav`, analizza i respiri,
  applica la riduzione (attenuazione/eliminazione/dimezzamento) sulle regioni.
  I marker nativi possono essere spostati dall'utente; il motore rilegge le
  posizioni correnti dei marker, non quelle memorizzate.
- **REAPER**: action `NL_Breath_Click_Studio` apre il pannello. Analisi,
  selezione regioni, applicazione e apprendimento dagli etichette.

## Test e verifiche

- **42/42 CTest Release PASS** (nessuno saltato).
- Test marker-move standalone: `standalone/tests/test_edit_engine.py` PASS
  (espansione/restringimento, taglio alle nuove posizioni, sorgente intatta).
- Test REAPER marker-move su audio reale: `reaper/tests/current_regions.lua`
  **PASS** su una copia reale da `materiale_flat` (harness isolato, opt-in,
  fuori CTest). Verifica: spostamento marker nativo -> apply -> il motore usa la
  posizione spostata; export apprendimento rilegge i bordi corretti; save/reopen
  preserva il bordo corretto in campioni sorgente.
- Test REAPER sul progetto utente `materiale_flat/Test_BreathClick.rpp`:
  `reaper/tests/user_project.lua` **PASS** (17 check). Il progetto viene aperto
  in sola lettura dal percorso originale (mai copiato/modificato/eliminato);
  3 item analizzati, marker nativi visibili, attenuazione renderizzata, copia
  `Test_BreathClick_edited.rpp` salvata solo nel sandbox, riapertura verificata.
  Ri-passato dopo il restyling GUI (c0ec00f): stesso esito **PASS** 17 check.
  Ri-passato dopo l'ottimizzazione build/pip (2026-12-16): **PASS**, progetto
  utente aperto dal percorso originale, mai copiato o modificato.
- Restyling GUI con identita' NL neon (c0ec00f, pushato): palette viola/magenta/
  ciano dal logo in `reaper/BreathClickStudio.lua` (fondo, pulsanti, selezione,
  eventi: respiro ambra, click/schiocco magenta), logo NL nel pannello
  Informazioni, waveform editor in ciano neon, fondali allineati a `editor/theme.h`.
  Info autore verificate: Nicola Lanci Voice Over, info@nicolalanci.com,
  www.nicolalanci.com, MPL-2.0.
- Test GUI REAPER (integration.lua, pannello reale con gfx): **PASS** dopo il
  restyling — pannello, lista tracce, pannello Informazioni e editing diretti
  funzionano con la nuova palette.
- Collaudo CLI su 3 copie reali da `materiale_flat` (originali intatti):
  analyze + process, -12 dB sui respiri, fuori intervalli 0.000 dB.

## Struttura e dati (riordino 2026-12-16)

- Audio originali in `materiale_flat`: **mai modificati**, solo copie nei test.
- Dati di addestramento in `AI_BreathClick/training_data/` (ex AI_Fiati,
  rinominato il 2026-12-16): **intoccabili** (dataset, pesi, rete, annotazioni
  in `_lavoro/modello`; strumenti in `strumenti/`), esclusi da Git.
- Archivio riordino unificato in `K:\AI\Auto_Editing\da eliminare\` (radice,
  canonico) con `INVENTARIO.tsv` e `README.md`. Vi sono consolidati: vecchio
  `da_eliminare` del repo, wav spaiati in radice, package RC2/RC3 in `dist/`,
  note release RC2/RC3 e progresso REAPER storico in `docs/`.
- Ottimizzazione cartella `build/` (2026-12-16, riordino_build_2026-12-16):
  spostati in archivio 3 staging `package_studio_1.0.0_*` obsoleti (~111 MB,
  superseduti dagli zip in `dist/`), `host_requests` (148 file transitori),
  `runs/current_regions_final`, `test_work` e `maintenance` (~9 MB). Build da
  ~284 MB a ~174 MB. Conservati: `bin/Release` (binari + modelli),
  `reaper_sandbox/portable`, `dist/`.
- Ottimizzazione pip `python_win` (2026-12-16): rimossi ~29 pacchetti non
  usati (librosa/numba/llvmlite, onnx/onnxruntime/onnxscript, requests,
  fsspec, networkx, intervaltree, ml_dtypes, sortedcontainers, ecc.).
  Conservati e verificati: numpy, soundfile, scikit-learn (+joblib, scipy,
  cloudpickle, narwhals come dipendenze), lupa, pip/setuptools/wheel.
  Import check OK dopo il riordino.
- Cronologia completa dei stati precedenti: `docs/STORICO_STATO.md`.

## Rilevamento clipping (RX 12 De-clip) — integrato 2026-12-16

Analisi REA dei 5 VST3 iZotope (`dareverse/`): tutti sono wrapper **PluginHooks
VST3** (exports `GetPluginFactory`/`PluginHookCallback`, import solo Win32, DSP
staticamente linkato e caricato a runtime come risorsa PE via "CorePath").
Su Windows non e' disponibile alcun decompiler (Ghidra/IDA/Kuna non
configurati, Hopper non supportato), quindi nessuna pseudocode estraibile:
l'integrazione e' a livello di funzionalita', non di codice. La funzionalita'
migliore replicabile e' il **rilevamento del clipping** (regioni al full scale).

- Nuovo `core/dsp/clip_detector.{h,cpp}`: `detectClipping()` raggruppa le
  finestre al full scale (densita' >= soglia, picco >= clipLevel) in regioni,
  emette `Detection` kind=Click, classificazione `"clipping"`.
- Cablato in `offline_analyzer` (percorso fast click-only e percorso completo),
  `DetectorSettings.detectClips` (default false, opt-in), codec, CLI
  (`bc_cli --detect-clips`, `bc_studio_cli --clips 1`), engine standalone.
- **Bug risolto**: la rete di sicurezza del merge scartava ogni click oltre
  `maxClickMs` (45 ms), cancellando le regioni di clipping (~50 ms). Ora le
  classificazioni `"clipping"` sono escluse da quel limite.
- GUI: colore arancio dedicato (`theme::kClipping`), titolo regione
  "Clipping - regione al full scale", e `"clipping"` aggiunto a
  `clickReviewRequired` (distorsione irreversibile -> da rivedere, non
  auto-riparata).
- Verifica end-to-end: `bc_studio_cli analyze --clips 1 --clicks 0` su un wav
  con regione full scale -> 1 evento `class=clipping`. **42/42 CTest PASS**.

## Collaudo "utente medio" e ri-ottimizzazione — 2026-12-16

Test GUI come utente non tecnico (nessun crash, gestione errori graceful):
- **Standalone editor**: smoke test (avvio, finestra, 18 controlli, menu) PASS;
  functional test (pulsanti Analizza/Seleziona/Riproduci/Stop, dimezzamento,
  drag sulla waveform) **PASS 21 controlli**. Editor su file `.wav` corrotto:
  non va in crash, resta vivo (gestione graceful).
- **REAPER**: integration.lua (pannello reale con gfx, editing diretti) **PASS**;
  user_project.lua sul progetto utente `materiale_flat/Test_BreathClick.rpp`
  **PASS** (3 item, attenuazione renderizzata, originale intatto — mai copiato/
  spostato/eliminato). CLI: file inesistente e argomenti mancanti -> errore
  pulito, exit 1.
- **Ri-ottimizzazione** (dopo test): rimossi `__pycache__` (gitignored,
  ricreabili) e scratch `build/test_work/managed` (output di test rigenerabili).
  Conservati per regola ferrea: `reaper_sandbox/portable` (106 MB, runtime
  REAPER dedicato) e `da eliminare/` (archivio canonico con manifest). pip
  `python_win` gia' minimale (20 pacchetti, tutti usati). Build 174 MB.
- **42/42 CTest PASS** dopo la pulizia. Git pulito (la pulizia ha toccato solo
  artefatti gitignored).

## Release 1.0.1 — pacchetti e pubblicazione — 2026-12-16

- Bump versione 1.0.0 -> 1.0.1 (CMake, distribution.py, Lua REAPER, version.h,
  packager, assert test). Commit `d37dc87` (provenance dei binari).
- Pacchetti generati e **verificati** (`verify_distributions` passed, 110 file):
  - `dist/NL_Breath_Click_Studio_Windows_Standalone_1.0.1.zip`
    SHA256 `7e36cc0f78d97a22c95a31864c7e1dd6fc5902bab3439bdf0ca1597c759922b9`
  - `dist/NL_Breath_Click_Studio_REAPER_Windows_Beta_1.0.1.zip`
    SHA256 `758a9e20c0db2d0b7ec4d74c5fc834ed5b3d2efaf59ec9b328bbf146fd977882`
- `index.xml` ReaPack rigenerato per v1.0.1 (raw dai file a commit `d37dc87`).
- Release note: `docs/RELEASE_1.0.1.md`. README (it/en) aggiornati ai link
  v1.0.1.
- **Pubblicazione GitHub completata**: tag `v1.0.1` e release
  https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.1
  con i due ZIP e `runtime-release.json` (upload verificato per SHA256).
  L'utente ha autorizzato la pubblicazione in autonomia ("consentimi
  l'utilizzo"); i link di download nei README sono ora attivi.
