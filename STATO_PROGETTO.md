# Release 1.0.0 pubblicata — 2026-12-16

GitHub Release v1.0.0 pubblicata su Nicotina4ever/NL-Breath-Click-AI con 5
asset: standalone Windows zip + sha256, REAPER Windows Beta zip + sha256,
runtime-release.json. Packaging con provenance verificata (SourceCommit
c00cf4c, version 1.0.0 nel binario e nei manifest). Branch
codex/breath-mouth-rc3 e tag v1.0.0 pushati. Marker spostati dall'utente:
test automatizzato in standalone/tests/test_edit_engine.py (espansione e
restringimento, taglio alle nuove posizioni, sorgente intatta) PASS; lato
REAPER gia' coperto da X.sync_markers (posizioni correnti lette dai marker
nativi). Collaudo CLI su 3 copie reali da materiale_flat (analyze + process,
-12 dB sui respiri, fuori intervalli 0.000 dB). current_regions.lua resta
opt-in e richiede un fixture con click reali: non in CTest, non un bug.
Prossima azione: ascolto professionale umano e verifica su Windows pulito.

# Promozione a versione stabile 1.0.0 — 2026-12-15

Branch codex/breath-mouth-rc3. Da RC3 a **1.0.0 stabile**: rimosso il suffisso
`-rc.3` da BC_STUDIO_VERSION; action REAPER, pannello, packaging e docs
aggiornati. Nuovo docs/RELEASE_1.0.0.md.

Restyling editor: nuovo editor/theme.h come unica fonte dei colori NL
(viola/magenta su fondo scuro); EditorColors resta alias storico. Menu
"Regione" riorganizzato in sottogruppi (selezione, modalita, applica a tutti,
riparazione, gain/durata), rimosse le voci di apprendimento duplicite e i
preset sparsi. DSP invariato.

Test: **42/42 CTest Release PASS** (nessuno saltato) dopo theme/menu e dopo il
version bump, inclusa l'identita Lua 1.0.0. Test GUI PowerShell: functional
21 controlli, gui_interaction 47 OK, review_workflow PASS. Collaudo su audio
reale (copie da materiale_flat, originali intatti con hash verificato): 3
respiri attenuati -12 dB, "fuori intervalli 0.000 dB" (audio esterno
bit-identico). REAPER portable: 4/4 test CTest reaper PASS (harness isolato).
Nessun asset ReaPack modificato (index.xml resta sulla RC2 pubblicata).

Commit locali: baseline NL/Studio, restyling, promozione 1.0.0. Push e tag
v1.0.0 da eseguire dopo il gate contenuti. Restano ascolto professionale
umano, Windows pulito/DPI.

# Ripresa operativa e identita NL — 2026-11-15

REAPER: singolo item e lista unificata delle tracce selezionate operativi.
Test nativo track_workflow: 224 controlli PASS, tre item sovrapposti/trim/rate,
FX e cue preservati, batch, Undo/Redo, feedback manuale; percentuale 30%:
13.440 campioni rimossi in compatta, durata invariata in sync. PCM esterno
agli interventi identico su tutti e tre gli output. Test pannello completo
81,4265 s PASS (Originale/Elaborato/Solo rimosso). Ascolto fisico NON eseguito:
dispositivo della portable indisponibile; chiamata trasporto verificata con stub.
CTests mirati reaper_lua/bridge/startup_state 3/3 PASS. Build bc_studio Release PASS.
Worker: rimosso launcher WSH non funzionante; avvio diretto, lease esclusiva,
ack avvio entro 20 s, retry lettura 8 s senza rilancio. Media nella RECORD_PATH
configurata (relativa o assoluta), fallback progetto; controllo job separato
in .nl-breathclick/jobs e ripulito dopo consumo, zero cartelle residue nell'ultimo
collaudo. Media preparati/render/Undo conservati: non sono temporanei sacrificabili.
Harness chiusura corretto (IsProjectDirty restituisce intero 0, non booleano),
chiusura della propria tab confermata dopo test. Nessuna automazione professionale.
AI_Fiati consolidato fisicamente in AI_BreathClick/AI_Fiati, ignorato Git:
134 file mossi senza copie, hash identici; aggiornati solo percorsi degli strumenti,
valuta --help PASS. Dataset/pesi/annotazioni non riscritti, nessun training.
Asset NL forniti copiati in assets/nl-logo.svg/png, icona ICO convertita e build
aggiornata, palette viola/magenta e testi Approva/Ignora/Applica approvate.
Due file hotfix superati in da_eliminare con manifesto; nessuna pulizia massiva.
Avvio: reaper/NL_Breath_Click_Studio_RC3.lua dalla Action List; standalone
build/bin/Release/bc_studio.exe. Nessun commit, pacchetto o pubblicazione.
Restano da collaudare ascolto professionale e catene/sessioni reali; section/reverse,
stretch marker e take envelope ancora rifiutati senza appiattire gli effetti.

# Correzione urgente REAPER — 2026-10-30

Sorgente sostituita: costruzione incrementale dei picchi, invalidazione item e
refresh arrange anche su cambio sorgente Undo/Redo e riapertura pannello.
UI essenziale, Altri comandi per le funzioni avanzate; frecce, Spazio, A/R,
Invio; etichette Respiri/Click ON/OFF. Marker degli eventi applicati nascosti,
confini conservati/editabili senza creare falsi conflitti. Attenua dB e Durata
50% distinti. Nessun intervento automatico sul REAPER professionale.
Portable unica: integrazione 107 controlli PASS (picchi dopo tre dimezzamenti,
Undo/Redo, FX/cue/trim/rate e PCM); pannello 28 controlli + audio PASS. API
array/peaks verificate dal callback Lua principale, non dalla coroutine harness.
Dimezza sync reale: 39.042 campioni di pausa, 1.392 campioni raccordati,
durata complessiva e PCM esterno esatti. Test Lua e shortcut PASS.
Nessuna build, ZIP, commit o pubblicazione. Stessa azione RC3 pronta al riavvio.
Lista unificata di tutti gli item della traccia NON implementata in questa
correzione urgente: resta la revisione per item, batch sugli item selezionati.

# Uso immediato nel REAPER professionale — 2026-10-29

Azione pronta da caricare manualmente dalla Action List:
reaper/NL_Breath_Click_Studio_RC3.lua. Usa il pannello esistente, forza il
motore RC3 locale (senza configurazioni globali), Fusion + respiri/click ON,
attenuazione iniziale -12 dB. Nessun accesso/esecuzione sul progetto professionale.
Analizza -> Mantieni sync -> Applica incluse; per i dubbi Filtro Da decidere,
Tutte/Includi e poi Applica incluse. Take con envelope/section/reverse e
stretch marker restano bloccate, senza appiattire FX o automazioni.
Test mirato su copia intera 81,4265 s con la regola automatica REAPER reale:
33 operazioni applicate, 3.908.471 campioni conservati, PCM esterno identico;
output in build/test_work/immediate_workflow/sicuri/original_edit.wav.
Il plan CLI grezzo ha tutti gli eventi non approvati: non va confuso con il
piano incluso dalla GUI/REAPER. Entry point controllato con stub isolato;
nessun nuovo collaudo automatizzato sul REAPER professionale, build, ZIP o push.

# Sorgenti aggiornati su GitHub — 2026-10-27

Push autorizzato e verificato via API: main pubblico **13a3b0da71dc94a7d3f0d3f188e230b2201cf04d**,
parent a8db874, snapshot corrente di sorgenti RC3 e riordino, 353 file.
Gate sull'intera storia pubblicabile: 11 commit / 7.468.566 byte blob,
zero problemi; escluse storia privata, note interne, dati, pesi e output.
**42/42 CTest Release PASS, 132,42 s, nessuno saltato** prima del commit.
CI remota: https://github.com/Nicotina4ever/NL-Breath-Click-AI/actions/runs/40571072044
avviata, esito da controllare. README IT/EN distingue sorgenti sperimentali
RC3 dai download RC2. Nessun tag, asset, indice ReaPack o release modificato;
RC2 confermata draft=false/prerelease=true, sette asset. public/main e'
il checkpoint pubblico recuperabile; codex/breath-mouth-rc3 resta attivo con
tutte le modifiche locali, senza reset o riscrittura della sua storia.

# Riordino operativo del progetto — 2026-10-27

Rimossi **1.045.282.218 byte / 5.246 file** rigenerabili: quattro vecchie
installazioni di verifica, fixture GUI ripetute e run REAPER conclusi non
aperti. Mantenuti tutti i progetti aperti, direct_10 del launcher, l'ultima
installazione verificata, build/toolchain, ZIP RC2/RC3, profili e feedback.
Hash identici su 721 file protetti prima/dopo la pulizia. Solo questo repo;
nessuna modifica ai dati esterni o alla storia Git. Dettaglio locale in
build/maintenance/cleanup_result.json; vecchi report nativi consolidati in
legacy_reaper_results.json nella stessa cartella, media rigenerabili rimossi.

Prevenzione: GUI worker/review/RC2 in slot marcati e bloccati sotto
build/test_work/managed, pulizia al successo, ultimo errore fino al retry.
REAPER senza WorkRoot riusa uno slot per script, verifica PCM/residuo prima
di liberare media, chiude solo le proprie schede e controlla le sorgenti
ancora aperte; KeepOpen/WorkRoot restano espliciti per il collaudo d'ascolto.
Dispatcher non accumula piu' i due file di ogni richiesta riuscita. Verifica
ZIP senza --work usa scratch auto-rimosso, TEMP/profili compresi. Preferenze,
chiavi cieche e sessioni umane in build/rc3 non rientrano nella pulizia.

Release build PASS; quattro CTest pertinenti PASS (42,03 s), incluso test
retention/concorrenza/percorso; controlli retention estesi ripassati. Native
REAPER 28 controlli PASS, stessa portable PID 18984; audio 3.908.471 campioni,
PCM esterno identico, residuo errore massimo 0. Entrambi gli ZIP a11b811
verificati con installazione isolata auto-rimossa; selftest CLI PASS.
All'inizio il nuovo harness ha avuto errori propri di inventario/inizializzazione,
poi corretti e riprovati: non erano difetti del motore. Nessun test fisico di
mouse/tastiera o Windows pulito aggiunto. Suite completa 41/41 precedente non
ripetuta; nessun cambio DSP/Auto in questo riordino. Conservate tutte le modifiche
in corso, nessun commit formale, nuovo ZIP o pubblicazione. Avvio con gli stessi
editor/Prova_RC3.cmd e reaper/Prova_RC3.cmd; proseguire il lavoro qui sotto.

# Sviluppo in corso da a11b811 — revisione delle take complete

Branch codex/breath-mouth-rc3; modifiche di questa sessione conservate nel
working tree, nessun nuovo checkpoint, ZIP o pubblicazione. Usare la build
di sviluppo con editor/Prova_RC3.cmd e reaper/Prova_RC3.cmd; gli ZIP restano
quelli del commit a11b811.

- Copertura: esteso il passaggio a due scale agli impulsi deboli a banda piu'
  larga, classe isolated_click_review solo in revisione. Contesto della
  sillaba protegge le release (una /k/ aveva mostrato una nuova falsa proposta
  prima della correzione). Tredici take: 14 nuove proposte, tutte le precedenti
  identiche; marker click espliciti entro 50 ms **5 -> 6/7**, un punto aggiunto
  a distanza 40,72 ms. Negativi verificati ancora **2/8** proposti, controlli
  p/t/k senza nuovi eventi. Non e' precisione/recall esaustiva ne' verita' per
  le nuove proposte. Restano click 22,294005 sul 2209 e tre marker respiro.
- Studio: pannello scorrevole, metodi click visibili, ascolto contestuale dei
  tre segnali con stop al confine (TimeMap per Elaborato), navigazione in
  ordine temporale dopo gli edit, zoom automatico degli eventi e viewport
  fermo sull'evento durante il contesto. Filtri Da decidere, impulsi/schiocchi,
  feedback riparazione; Segnala accessibile senza cercare nel menu generale.
  Contatori distinguono proposte non decise, esclusioni e rinunce di sicurezza.
  Export piano/report
  conserva anche negativi, eventi non inclusi e giudizi; il motore non li applica.
- WaveOut: limite di fine ascolto, completamento alla posizione corretta,
  generazioni di trasporto e refill serializzato con Stop. Non reinserire piu'
  un header DONE nella coda prima di riempirlo: poteva ciclare se tutti i
  buffer finivano insieme. Errori di scrittura fermano la coda e sono visibili.
- REAPER: stessi nuovi filtri, P/N e pulsanti, ordinamento aggiornato e maniglie
  distinte anche per click stretti; contesto arrotondato a campioni interi per
  evitare string.format su mezzi campioni. Una sola portable, PID 18984.
- Esperimenti scartati: matching dei cicli non separa i casi reali; YAMNet ONNX
  pubblico (audiomagic/yamnet-onnx, rev f25b741c2f0bdc6d7e6db24b5fddda23347dbafd,
  SHA d3835ffbbd4a1bb3e777f0ca217b5007907f5171dd5d17c4236b95b2af8f908e),
  provato con runtime Python gia' presente, non recupera i tre respiri mancati.
  Rimane solo sotto build/rc3/adaptive/yamnet, fuori Git e dalla distribuzione.
  Respiro su finestre 2/4/8 s aumenta alcuni score ma non recupera quei tre
  punti: non adottato. Nessun cambio a pesi, Auto, preferenze o training.
- **41/41 CTest PASS, 128,70 s**, zero saltati; regressioni mirate durante il
  lavoro. GUI Win32 copre navigazione, metodi, Undo, range dei tre segnali,
  scroll, etichette/feedback fino all'export; test WaveOut silenzioso con
  range di un campione e restart rapidi. GUI su take reale: tre modalita',
  tutti i confini uguali alla CLI e durata preview invariata. Evidenze in
  build/rc3/adaptive (detection_validation.json, ctest_final.log,
  standalone_recording_final/result.json, native*_final.log); test nativo
  nella portable: **28 controlli** su filtri, bordi, Undo, A/B/residuo e durata.
  Dopo il solo riepilogo delle rinunce, test GUI review ripassato (overview_test.log).
  Nessun nuovo test con input fisico o Windows pulito. Controllo audio anche
  del run finale: 3.908.471 campioni invariati, residuo esatto (rinuncia sicura).

Prossimo lavoro concreto: annotazioni di intervallo sui mancati e raccolta
di positivi/negativi vocali indipendenti per migliorare la separazione click/
transienti; non abbassare indiscriminatamente le soglie e non trattare i nuovi
eventi come conferme umane. Restano ascolto professionale, Windows pulito/DPI.

# NL Breath Click Studio — analisi completa interrompibile

Continuazione di **8034654**, branch codex/breath-mouth-rc3. Nuovo intervento:
**Make whole-file analysis responsive and cancellable**.

- Analisi completa su worker, avanzamento per fase e Annulla; interrompere
  o chiudere conserva regioni, etichette, anteprima e Undo precedenti.
  UI protetta da edit/analisi concorrenti; batch interrotto al file corrente.
- AnalysisControl condiviso/SDK: risultato pubblicato solo a successo,
  cancellazione DSP/feature e terminazione ORT del singolo run, thread uniti.
  Lettura audio e caricamento modello verificano l'annullamento fra le fasi.
  Algoritmi Auto, ricostruzione e rilevamento invariati.
- **39/39 CTest PASS, 126,92 s, nessuno saltato**; poi solo test GUI del worker
  ripetuto per l'indicatore di avanzamento. DSP/AI/Fusion con probabilita' e
  regioni identiche con/senza controllo; stop ORT misurato circa 46 ms sul
  sintetico lungo. GUI Win32: risposta, annullamento, edit/Undo intatti,
  retry e chiusura. Consumer SDK installato compilato/eseguito.
- Evidenze: build/rc3/professional/ctest_analysis_worker_final.log e
  sdk_analysis_worker.log. Consegna corrente dist/rc3; BUILD_INFO.json nei
  pacchetti identifica il commit effettivo. Avvio editor/Prova_RC3.cmd e
  reaper/Prova_RC3.cmd. Pulizia rifiutata abbandonata; nessuna pubblicazione.
  Restano gli stessi limiti percettivi/copertura/Windows pulito sotto indicati.

# NL Breath Click Studio — take complete, profili separati e build locale

Branch **codex/breath-mouth-rc3**, base **334fa0a**. Checkpoint:
**Improve whole-take click review and independent personal profiles**.

- Rilevatore condiviso a due scale per schiocchi a banda limitata: contesto
  bilaterale, durata/periodicita' e protezione dei transienti; nuove ipotesi
  solo in revisione. Nessun nuovo modello/runtime. Passata click-only senza
  FFT dei respiri e vecchi diagnostici inutilizzati. Su 81,43 s: circa 0,24 s
  per il piano click-only in questa macchina; nessun confronto di velocita'
  con un'altra macchina/versione. Generatore e algoritmo di riparazione separati.
- Tredici take intere, **26,12 minuti**, originali ricontrollati con SHA-256.
  Tre take annotate: 10 nuove proposte, click espliciti coperti entro 50 ms
  **3 -> 5 su 7**, respiri **25/28** invariati. Negativi verificati ancora
  2/8 proposti, mai riparati automaticamente; p/t/k anche con contesto aggiunto
  senza nuove proposte. Nuove ipotesi nelle altre take non sono verita' umana.
  PCM automatico delle tre take identico al precedente. Restano due punti click
  e tre punti respiro senza copertura; marker sparsi, non recall esaustivo.
- Standalone: selettori respiri/click e metodo visibili nella barra. Avvio
  con analisi combinata se disponibile, scelta salvata; default Studio uguali
  alla CLI/REAPER (margini 5/10 ms, -12 dB), progetti/sessioni preservati.
  Corretti filtro e slider che coprivano strumenti/azioni del pannello.
- REAPER: Tutte seleziona solo eventi visibili; cambio filtro pulisce la
  selezione nascosta. Sincronizzazione arrange rispetta categoria/filtro e
  somiglianza dei confini: un click stretto non cede a un respiro sovrapposto.
  Nuove categorie click non vengono autoapprovate per omissione del client.
- Calibratori personali separati respiri/click, disponibili in entrambi gli
  host e worker Windows/POSIX. Schema respiro 2 compatibile, click 3 esplicito;
  split PCM per registrazione, soglia solo training, rifiuto dei peggioramenti.
  Decisioni umane e altra categoria intatte; negativi legacy risolti in base
  al tipo di regione. Nessun training/promotion implicito o fine-tuning ONNX.
- Tre conferme d'ascolto dell'utente salvate senza sovrascrivere preferenze in
  build/rc3/listening_feedback/user_confirmed_breaths_334fa0a.json; sessioni
  utilizzabili in build/rc3/professional/reviewed_sessions. Nessuna copia audio.
- **Release build e 37/37 CTest PASS, 121,44 s, zero saltati**. Harness DSP
  sintetico ora sceglie esplicitamente DSP; il default combinato e' verificato
  su audio reale nella GUI: 18 respiri / 237 click / 255 insieme, tutti i
  confini uguali alla CLI e durata preview invariata. Schermata reale salvata.
  REAPER unica portable PID 18984: 60 controlli professionali e 18 sul nuovo
  click reale/pannello/A-B/residuo/Undo; PCM e residuo coerenti. Prima prova
  corretta per attendere il worker del pannello, distinto dal bridge del test.
- Auto invariato; estratto 5 identico nei tre metodi, voti e RC2 intatti.
  Evidenze in build/rc3/professional: validation.json, frozen_regressions.json,
  ctest_release_final.log, standalone_recording_final/result.json; run nativi
  rc3_professional_ready e rc3_professional_mouth_final. Nessun nuovo test con
  input fisico del mouse o Windows pulito; niente nuove portable.

Consegna locale nei due ZIP correnti dist/rc3, stessa versione RC3; hash,
commit effettivo e verifiche di installazione in
build/rc3/professional/install_result.json e dist/rc3/SHA256SUMS.txt. Non usare gli ZIP RC2 per queste
funzioni. Nessuna pubblicazione/tag. Avvio locale: editor/Prova_RC3.cmd e
reaper/Prova_RC3.cmd. Restano ascolto professionale delle nuove proposte,
annotazioni piu' complete dei mancati e Windows pulito/DPI per la stabile.
Registro evoluto candidati/rollback dei profili e aggiornamenti supervisionati
restano estensioni future; nessuna promessa di riparazione completa della
saliva sovrapposta alla voce.

# NL Breath Click Studio — regioni correnti e recupero prudente, 27 ottobre 2026

Branch **codex/breath-mouth-rc3**, base **3b3403b**. Checkpoint locale:
**Validate live regions and add conservative breath review proposals**.

- Standalone verifica piano effettivo + revisione PCM prima dell'ascolto
  elaborato/applicazione. Nessun affidamento esclusivo sulle notifiche GUI.
  Regressione reale: Cancella regioni lasciava una vecchia anteprima valida;
  ora l'ascolto la ricalcola. Cache originale aggiornata anche per modifiche
  PCM a durata invariata, Undo e documenti diversi; nessun hash audio continuo.
- REAPER mostra i bordi di tutte le proposte, anche non approvate. Marker
  spostati nativamente aggiornano il render prima di Elaborato/Solo rimosso;
  gli anchor immutati alle giunzioni compattate non passano da un'inversa
  ambigua. Bordi mancanti/duplicati/invertiti marcano solo l'evento interessato:
  un ambiguo non applicato non blocca altri validi; un ambiguo gia' applicato
  deve essere risolto prima di ricostruire quella take. Nessun uso delle vecchie
  coordinate. Ricreare gli stessi confini numerici ripristina anche un marker mancante.
- Raccordi Taglia/Dimezza limitati ai campioni INTERNI alla regione approvata.
  Taglio senza margini: durata esatta, zero fade/crossfade esterno. Con manici
  interni espliciti resta l'overlap-add, contabilizzato nel report e nella
  TimeMap. Regressioni campione per campione fuori regione, manuale/automatico;
  test crossfade e GUI aggiornati con margini interni espliciti.
- Nuove proposte **solo in revisione**: AI 80–200 ms con evidenza >=0,2 e
  contesto non troncato; frammenti DSP con gap <=10 ms, supporto >=90 ms
  (default), span <=400 ms, gate pausa e corroborazione AI. Riutilizzate
  feature/probabilita' della stessa analisi, nessun nuovo peso o runtime.
  Classi ai_short_review / dsp_fragment_review non approvate in Core,
  standalone, process e REAPER, anche durante riconciliazione. Una /t/ al bordo
  aveva evidenza AI spuria: il controllo di contesto impedisce quella proposta.
- Tre registrazioni intere, nove modalita' Fusion: **tre nuove proposte**,
  [6,255–6,470] sul 2209, [6,395–6,538] sul 1921, [52,755–52,850] sul 1922.
  Vecchie proposte identiche, **PCM automatico identico** sui tre file.
  Marker respiro coperti entro 250 ms: **22→25 su 28**; restano 8,41 e 11,44
  sul 1921 e 10,4 sul 1922. Non e' una stima esaustiva di recall/precisione.
  Click espliciti ancora 3/7 coperti, quattro mancati; due marker generici
  separati. Negativi click 2/8 invariati; p/t/k reali senza nuove proposte di
  respiro e PCM automatico intatto. Auto e click_repair.cpp invariati, clip 5
  identico per tutti e tre i metodi, voti/archivi/originali ricontrollati.
- Learning export rilegge i marker e converte l'offset originale corrente;
  salta esplicitamente gli esempi con bordi ambigui, senza cancellare label
  nel progetto. Calibratore resta quello personale dei respiri; nessun
  adattatore click/preferenze o training neurale automatico aggiunto.
- **Release build, 37/37 CTest PASS, 120,27 s, zero saltati**. REAPER reale,
  unica portable (PID 18984): 16 controlli regioni/etichette, 102 integrazione
  (tre dimezzamenti, Compatta/Sync, offset/rate/trim/split, FX/cue, Undo/Redo,
  riapertura e pannello), 8 sul nuovo respiro della registrazione intera,
  58 multi-item/professionale. PCM delle take fuori dagli eventi esatto;
  primo avvio ha atteso realmente il countdown per 19,36 s, continuando
  normalmente la valutazione. Test successivi hanno riusato lo stesso processo.
  Non nuovo collaudo con mouse fisico. Corretti un caso reale di ripristino
  marker e l'ordine d'inizializzazione della selezione nel nuovo harness GUI.
- Ricognizione: FFmpeg adeclick gia' disponibile, provato su riferimento
  sintetico e p/t/k anche con 100 ms di contesto. Cambia anche consonanti:
  non adottato; numeri non certificano il danno percettivo. Candidato fonetico
  HF da 1,26 GB solo esaminato, non scaricato/provato. IA De-Esser studiato
  come riferimento futuro, nessun modulo Spectral S Repair implementato.

Evidenze: build/rc3/consolidation/{validation,native_summary}.json,
ctest_release.log, ffmpeg_benchmark/result.json; run nativi
build/reaper_sandbox/runs/rc3_{current_regions_learning,consolidation_integration,
short_breath_review_fixed,consolidation_professional}. Audio e output privati
solo sotto build. ZIP RC2/RC3 precedenti invariati: non contengono queste modifiche.

Prossima azione: ascoltare le sole tre nuove proposte con contesto in
build/rc3/consolidation/CONTROLLO_RESPIRI.html e verificare i confini. Poi
annotazioni a intervalli dei quattro click/tre respiri rimasti, distinguendo
limiti del confronto da mancati reali; nessun abbassamento globale delle
protezioni. Restano ascolto professionale e criteri Windows pulito/DPI per la
stabile. Nessuna pubblicazione, tag, nuovo pacchetto o modifica alla RC2.

# NL Breath Click Studio — esiti reali e preferenza Lineare, 27 ottobre 2026

Branch **codex/breath-mouth-rc3**, base **857e81f**. Checkpoint locale:
**Report actual click repair outcomes without changing audio**.

- Sul clip 5 di 56f2459, **[256751,257304)** a 48 kHz
  (5,348979–5,360500 s), Lineare corretta conserva tutti i **553 campioni**:
  declined=true, applied=false, unsafe_manual_reconstruction. Anche Burg/Auto
  preservano quel punto. Il disturbo non e' stato riparato.
- Preferenza specifica per l'intero clip Lineare corretto salvata solo in
  build/rc3/repair_outcomes/feedback_56f2459_clip05_linear_20261027.json:
  hash render/sorgente, checkpoint, esito, training_eligible=false. Nessuna
  label click inferita, aggiornamento del profilo o modifica ai voti precedenti.
- Core/CLI: outcome esplicito e event_outcomes anche per proposte non trattate.
  Standalone: Riparato / Intatto per sicurezza / Da rivedere, con esito del
  render reale; export riusa lo stesso audio, modifiche/Undo/cambio file
  invalidano gli esiti. Stato non coperto dalla label negativa reinclusa;
  sistemata la sovrapposizione grafica fra stato e confini. Auto/Lineare/Burg
  confrontabili per evento, tutte le protezioni e click_repair.cpp invariati.
- REAPER: stessi esiti in lista/marker, separati da inclusione e feedback;
  persistono con Undo/Redo e salvataggio. Cambio metodo/confini invalida il
  rifiuto precedente. La prova nativa ha trovato un render batch superfluo:
  anchor e metadata bcs_* ora esclusi dalla firma DSP. Silenzia e riparazione
  con confini identici mantengono esiti distinti.
- **Release build, 37/37 CTest PASS, 119,88 s**, zero saltati, GUI standalone
  compresa. Ultime 3 regressioni mirate PASS, 1,23 s. Log in
  build/rc3/repair_outcomes/ctest_delivery.log. Run intermedi corretti:
  path del piano riutilizzato nel test Python; assert GUI nuovo contro binario
  non ancora ricompilato (ctest_final.log); batch REAPER con metadata variati.
- **REAPER nativo disponibile**, stesso PID 36884, unica portable esistente,
  gate pronto prima del test: **38 controlli PASS**, tre modalita', protezione
  manuale/Auto su 553 campioni, riparazione, bypass, A/B/residuo, Undo/Redo,
  salva/riapri, niente doppie take/tracce. Audio delle take: fuori regione
  intatto, residuo esatto, PCM del rifiuto esatto. Evidenza in
  build/reaper_sandbox/runs/rc3_repair_outcomes_delivery/{result,click_audio_validation}.json.
  Test tramite API REAPER reali, non nuovo collaudo con input fisici.
- Clip 5 reale: tre metodi identici al 56f2459 e fra standalone/CLI/worker
  REAPER, durata 384000 campioni. Altri quattro render Lineare invariati.
  repair_outcomes/regression.json; 3 originali/CSV, 97 file del confronto e
  7 archivi RC2/RC3 verificati con hash. Nessun nuovo ZIP o pubblicazione.
- Copertura intere registrazioni: tre marker click sotto soglie locali;
  presso il quarto rapporto energia derivata/segnale **0,00466**, protezione
  di banda **0,035**. Diagnostica, non nuove annotazioni umane. Esperimento
  soglia 0,55→0,45: proposte **409→619**, categorie ammissibili automatiche
  **45→65**, un solo marker aggiunto entro 50 ms (37,28 ms), negativi 2/8.
  **Non adottato**: nessuna prova di precisione sulle 210 proposte aggiunte.
- Sei respiri mancati: trace DSP con isteresi/inviluppo, frammenti quasi
  tutti sotto 90 ms; altri due casi fermati dal gate pausa. CSV arrotondato,
  non probabilita' AI. Diagnostiche locali missed_{click,breath}_gates.json
  e threshold_experiment/result.json sotto repair_outcomes. Nessuna soglia
  di produzione, modello o selettore Auto modificato.

Prossima azione: approfondire raggruppamento dei frammenti prima del filtro
90 ms e probabilita' AI sui sei respiri; verificare click deboli con intervalli
annotati e negativi vocali prima di allentare soglie. Restano quattro punti
click espliciti e sei respiri scoperti sui marker sparsi, due marker click
generici separati. Mancano copertura/qualita' accettabili e collaudo
professionale per la 1.0. RC2 e ZIP RC3 precedenti intatti, binari locali aggiornati.

# NL Breath Click Studio — feedback e mancati, 27 ottobre 2026

Branch **codex/breath-mouth-rc3**, da **56f2459**. Nessun training o modifica
ai pesi. Stato reale e lacune in docs/DEVELOPING.md: il calibratore personale
filtra soltanto proposte di respiro; click/preferenze non hanno un adattatore
personale. Manifest supervisionati curati, registro candidati/attivo/rollback
e aggiornamento dei rilevatori restano da realizzare. L'identita' PCM protegge
copie intere; per crop autonomi serve provenienza dalla registrazione madre.

- Nuovo passaggio per impulsi deboli **solo in revisione**: mantiene eventi,
  score e confini precedenti, non li fonde con i nuovi; categoria esplicita
  low_level_impulse, non approvata in Core/standalone/REAPER. Resta il controllo
  di impulsivita', periodicita', banda e durata. Nessun allentamento di Auto.
- Tre registrazioni intere, 183,31 s: **19 proposte aggiunte (9/3/7)**;
  un punto click prima mancato a 19,409 s ora dista **7,49 ms** da una proposta.
  Gli altri **quattro click espliciti e sei respiri** rimangono aperti; due
  marker click sono generici. Riferimenti sparsi, non precision/recall esaustivi.
  Negativi verificati: ancora **2/8 gruppi** riproposti, nessun incremento.
  Nove modalita' Fusion, vecchi eventi identici e **PCM automatico identico**
  su tutti i file (build/rc3/adaptive_review/final_validation.json).
- Analisi dei punteggi DSP su 01-261015_1921: presso i tre respiri mancati
  ci sono sequenze frammentate di circa 5–80 ms. Nessun abbassamento cieco di
  durata/porte contro le consonanti. Trace in breath_1921.csv e
  negatives_and_breaths.json; non e' una conferma percettiva o diagnosi AI.
- Standalone: sulla selezione temporale, tasto destro → Respiro/Click non
  rilevato. Sull'evento: falsi positivi distinti e Riparazione insoddisfacente.
  Giudizio e trattamento richiesto sono separati dalle label; non cambiano
  inclusione, audio, stato applicato o idoneita' training. Undo/Redo, rianalisi,
  sessione/progetto, export e cancellazione del giudizio preservati.
- REAPER: menu **Segnala**, medesime azioni, nessun render per un giudizio.
  I campi repair_feedback/repair_feedback_method persistono nei metadata e
  non entrano nella firma audio. Riconciliazione conserva i giudizi espliciti;
  stringa vuota NON e' feedback (regressione Lua). Test Lua di metadata/pannello,
  non nuova prova GUI REAPER nativa: l'host era gia' indisponibile.
- **Release build, 37/37 CTest PASS, 118,25 s**, nessun salto. GUI reale:
  feedback senza variazioni PCM/label, un Undo, persistenza e mancato dalla
  selezione a zoom adeguato. Corrette due assunzioni del test: indice regione
  cambia con rianalisi, e un drag sub-pixel non seleziona un intervallo.
  Nuove prove di persistenza/nessuna contaminazione training, impulso debole
  non corretto automaticamente; p/t/k reali intatti, mix rischiosi conservati.
- **15 render** dei cinque estratti sulle regioni del confronto: PCM identico
  alla correzione 56f2459, Auto e protezione del salto invariati. Originali,
  CSV, studio e ZIP RC2/RC3 precedenti ricontrollati con SHA. Audio, voti e
  risultati restano sotto build; nessun nuovo modello, runtime o portable.
- NL Spectral S Repair: solo contratto futuro in docs/INTEGRATION_API.md,
  separato da click/respiri e dalle capability attuali. Nessuno stub o modulo
  presentato come implementato, nessun rinvio della 1.0 per questa estensione.

Prossima azione: ascolto mirato dei punti mancati (adaptive_review/CONTROLLO_MANCATI.html)
e della correzione gia' pronta (artifact_fix/listening/ASCOLTA_CORREZIONE.html).
La copertura resta da completare senza danneggiare consonanti; il profilo
non puo' risolvere mancati mai proposti. Poi collaudo nativo REAPER quando
l'host e' disponibile, e restanti criteri Windows/DPI/FX/profilo reale.
Binari locali aggiornati; ZIP precedenti non contengono questo aggiornamento.
Nessuna pubblicazione, tag 1.0, modifica RC2 o ai dati professionali.

# NL Breath Click Studio — artefatto confronto RC3, 27 ottobre 2026

Branch **codex/breath-mouth-rc3**, da **91963e1**. Nuovi voti decodificati con
scripts/summarize_listening_feedback.py, senza training o nuove label:
**Auto 2, Lineare 1, Burg 1, parita' 1**. case_01_voice A=Auto;
case_02_voice C=Lineare; holdout_02 parita'; new_holdout_01 C=Burg;
new_holdout_02 B=Auto (A=Burg, C=Lineare con artefatto segnalato).
Senza il caso con artefatto: una preferenza per metodo e una parita'. Segnale
favorevole rispetto a 0/9 Auto, non confronto statistico fra corpus identici.
Tutti i cinque estratti votati, compresi gli ex holdout, ora sono sviluppo.

- Causa isolata: **5,348979–5,360500 s**, 553 campioni a 48 kHz, proposta
  speech_overlap forzata dal confronto a parita' di regioni. Le strategie
  manuali saltavano le protezioni di ricostruzione. RMS originale 0,041003,
  Burg 0,002768 (−23,4 dB), Lineare 0,013269 (−9,8 dB): frammento soppresso,
  non campioni rimossi/spostati. Dentro 5–6 s Burg e Auto sono identici FUORI
  da quei 553 campioni; Auto li conservava. Nessuna prova di nuovo click
  confermato/falso positivo dedotta dai voti; il rilevatore resta invariato.
- Correzione nel motore condiviso: anche Lineare/Burg verificano il rischio
  della ricostruzione scelta su contesto intatto prima di modificare i canali.
  unsafe_manual_reconstruction conserva l'originale e segnala la rinuncia;
  nessuna attenuazione/fallback nascosta. Stesso budget di Auto, il cui
  selettore NON cambia. Interpolazione lineare di micro-eventi ai bordi
  resta possibile quando manca contesto; nessun blocco generale per durata.
- Regressione sintetica in tests/test_mouth_click.py: 553 campioni di voce
  non predicibile, rifiuto manuale stereo atomico; click realmente
  ricostruibile di IDENTICA durata ancora riparato dai tre metodi. Fallisce
  sulla vecchia build e passa sulla correzione. Burg sul riferimento breve
  noto resta efficace; nessuna pretesa di qualita' percettiva da questi numeri.
- Release build e **37/37 CTest PASS, 119,12 s**, nessun salto. Ultimo test
  mirato con metadati fixture e micro-interpolazioni ai bordi PASS, 1,05 s.
  p/t/k pubblici reali
  PCM intatti; tre mix rischiosi conservati anche manualmente. Nessun download.
- Cinque estratti rielaborati sulle identiche regioni/approvazioni: Auto
  PCM identico in tutti, durata e campioni fuori regione intatti, residuo
  coerente. Nel punto problematico Lineare/Burg ora conservano tutti i
  campioni originali. **15 confronti standalone session-export / CLI /
  worker PowerShell REAPER: PCM identico** (frontends/result.json).
  Finestra REAPER nel PID 36884 ancora non pronta: gate 5 s fallito prima
  degli input, nessuna nuova prova nativa dichiarata, nessuna nuova portable.
- Evidenze private in **build/rc3/artifact_fix/**: verdetto.json, ctest.log,
  listening/result.json, frontends/result.json, public_audio/result.json.
  **listening/ASCOLTA_CORREZIONE.html**: estratto 5 in alto, prima/dopo,
  Auto invariato e Solo rimosso; gli altri quattro sotto. Non e' cieco.
  Generatore riproducibile scripts/review_click_artifact.py. Audio/voti/
  studio precedente intatti; nessun output privato nei commit o nei pacchetti.

Prossima azione: ascolto della correzione, soprattutto il punto segnalato e
le alternative manuali ora rifiutate sugli altri estratti. La build locale
ha la correzione; **ZIP RC3 3c15d4f ancora invariati**, non presentare quei
pacchetti come corretti. Restano i limiti di copertura, collaudo nativo GUI,
Windows pulito/DPI/FX/profilo reale del registro sotto. Nessun push, tag,
pubblicazione 1.0 o modifica alla RC2. Checkpoint locale successivo a 91963e1.

# NL Breath Click Studio — collaudo professionale pre-1.0, 26 ottobre 2026

Branch **codex/breath-mouth-rc3**, da 14497f9. **Auto v3 congelato**: sorgente
click_repair.cpp coincidente con il SHA del confronto cieco; nessun cambio
a rilevatori, modelli o parametri di default. Studio cieco dei cinque estratti
preservato, manifest locale di 97 file in pro_validation/blind_freeze.json.

Correzioni riproducibili:
- Zoom sulla selezione chiamava Adatta alla finestra: ora centra il passaggio
  con contesto e conserva selezione/Undo. Nuova regressione GUI, fallita sul
  pacchetto precedente e passata sulla correzione.
- REAPER rianalisi: merge_review approvava tutti i nuovi click, compresi
  speech_overlap/mouth_click/vocal_transient. Ora usa la stessa regola della
  prima analisi e non sopprime un click per sovrapposizione a un respiro editato.
- Batch REAPER: evita di riscrivere gli item gia' applicati, continua sui
  pendenti; batch interamente invariato non crea render o Undo. Il singolo
  comando gia' applicato conserva il controllo contro doppie applicazioni.

Prove effettuate (report privati in **build/rc3/pro_validation/**):
- Release build PASS; **37/37 CTest, 117,43 s**, nessun salto (ctest.log).
- Tre registrazioni complete, **183,31 s**: sei combinazioni DSP/Fusion e
  respiri/click/entrambi per file. Eventi/score/classificazioni identici per
  categoria da sola/insieme, click-only senza AI; durata e PCM fuori dagli
  interventi esatti, originali/CSV immutati (full_recordings/result.json).
- GUI standalone su copia vocale: selezione, zoom, dialoghi, singolo/multiplo,
  bypass, player Originale/Elaborato/Rimosso, Undo/Redo, sessione ed export
  coerenti; tre modalita' GUI su registrazione intera PASS. Batch GUI sui tre
  file completi e WAV/MP3/FLAC da voce reale, anche Unicode/MAX_PATH, PASS.
- Nuovo REAPER professional.lua: **58 controlli** sul backend di sviluppo,
  singola portable PID 36884, due item e take alternativa preesistente,
  estremi a un campione dal bordo, modalita' indipendenti, proposta dubbia
  non approvata, singolo vs multiplo, A/B/rimosso, cambio take durante render,
  errore sul secondo item con rollback di entrambi, Undo/Redo multiplo,
  batch invariato e riapertura. PCM fuori regioni esatto, residuo errore 0.0.

**Limiti di qualita' emersi, non nascosti dal PASS funzionale:**
- CSV manuali puntuali: Fusion vicino a **22/28 respiri a 250 ms**, **2/9
  punti click a 50 ms**. Due marker sono generici "silenzio e click". Altre
  tolleranze nel report; nessuna precision/FP derivata dalle proposte senza
  marker, riferimenti non esaustivi. I punti vanno ascoltati prima di
  attribuire ogni distanza al rilevatore. Nessuna ottimizzazione sui numeri.
- Revisione preesistente con SHA audio coincidente: 13 label negative in
  **8 gruppi distinti**, 2 riproposti da DSP/Fusion, **0 riparati automaticamente**.
  Tre missed_breath gia' registrati restano non rilevati con i parametri
  provati (verified_negatives/result.json). Nessun training o modifica ai dati.
- Pagine locali CONTROLLO_RILEVAMENTO.html nelle due cartelle del report:
  ascolto diretto dei punti con contesto. Il confronto cieco resta separato.

Chiusura e ripresa dopo quota (stessa cartella pro_validation):
- **Checkpoint prodotto/binari 3c15d4feccbd03607f38c6b6015791548666a0d5**.
  Entrambi gli ZIP RC3 gia' generati corrispondono a questo commit; non
  ricompilati al rientro. Standalone: **dde5414cd3ec8b52c1a24e1a0e91650e0f86f22ddae9630c008bd51a562d80fb**;
  REAPER: **3198a7e6cf8bc934fb125cf304a02117bbd2a59b5214968c665bbac8df268639**.
  dist/rc3/SHA256SUMS.txt riallineato; nessuna pubblicazione RC3.
- Pacchetto standalone: sette suite GUI, **111 file/33 dipendenze PE** PASS.
  Installazioni indipendenti PASS in cartelle vuote sul Windows esistente
  (install_result.json), non su VM pulita. REAPER dal pacchetto nel solo PID
  36884: **103** controlli editing/TimeMap, **31** click e dialogo Bordi,
  **59** multi-item/take professionali; PCM/residuo PASS. Non ripetuti al
  rientro. Auto PCM identico per 10 confronti, 97 file ciechi e RC2 preservati.
- Harness mouse/tastiera: GetCursorPos falliva con accesso negato, NON per
  movimento utente. Ora controlla gli esiti Win32 e la posizione anche prima
  del clic di attivazione. Compilazione e sola lettura del puntatore PASS
  fuori sandbox, senza input. Tentativo GUI finale rc3_pro_package_gui_access:
  **NON ESEGUITO**, timeout 90 s della finestra principale nel PID esistente,
  nessuno script/input inviato (initialization_host.json). Nessun riavvio o
  nuova portable. Restano da provare fisicamente drag visibile, clic singolo,
  Undo/Redo e Spazio; procedura breve in docs/TESTING.md. Nessun difetto GUI
  dedotto da questi errori di inizializzazione.
- Al rientro **5/5 CTest pertinenti PASS, 6,95 s** (ctest_resume.log): Lua,
  bridge, stato startup, motore click, worker. La suite completa 37/37 sopra
  resta quella del prodotto corrente; nessun test saltato al suo interno.
- Follow-up senza rianalisi: inspect_markers.py, full_recordings/marker_followup.json
  e CONTROLLO_MARKER.html, tutti locali sotto build. Due marker click generici;
  cinque click espliciti senza proposta anche a 100 ms, sei respiri senza
  proposta anche a 500 ms. Un click finale e' a 24,34 ms dal marker, quindi
  dipende dalla tolleranza 20 vs 50 ms. Nei cinque click mancati il picco del
  residuo entro 50,5 ms e' 0,000234–0,000829: sotto il gate assoluto 0,001.
  Mancati rispetto alle etichette umane preesistenti, non nuovo ascolto
  professionale. WAV/CSV originali e copie ricontrollati con SHA. Nessuna
  modifica a soglie, rilevatori, Auto o dati di apprendimento.
- Integrita' finale PASS in delivery_result.json/final_integrity.log:
  ZIP e manifest/commit coerenti, checksum RC3 aggiornati, nessun audio o
  progetto privato nei due ZIP, SHA dello studio cieco e RC2 ricontrollati.
  Sintassi PowerShell del driver PASS (harness_syntax.json). Qualita'
  percettiva e input GUI fisico restano esplicitamente non certificati.

Prossima azione concreta: ascolto dei punti espliciti nel CONTROLLO_MARKER.html
locale, precisando gli intervalli senza trasformare automaticamente i marker
generici in click mancati; poi valutare una correzione mirata del limite di
livello contro negativi verificati e consonanti. Attendere separatamente i
nuovi voti ciechi Auto. **Copertura non ancora certificata**, non e' solo una
questione di tolleranza. Windows pulito, DPI 125/150%, breve GUI REAPER fisica,
ascolto su dispositivo/FX professionali e profilo personale end-to-end reale
restano non certificati. Checkpoint di chiusura: commit locale successivo a
3c15d4f, solo harness e documentazione, senza cambiare i binari confezionati.
RC2/ReaPack invariati; nessun push, tag o pubblicazione.

# NL Breath Click Studio — voti ciechi e Auto v3, 26 ottobre 2026

Branch **codex/breath-mouth-rc3**, da a54983d. Decodificato l'export dello studio
bc8df1898a9fa184930bd0a1: **Lineare 5, Burg 4, Auto 0**; sui tre prima tenuti
da parte 2/1/0. Un ascoltatore, preferenze per estratto: nessuna accuracy o
etichetta click dedotta. Sul primo estratto Auto rimozione 1/5, voce 5/5;
Lineare 4/4, Burg 5/5, artefatti 1/5 tutti. Voti e vecchio confronto intatti.

- Corrette due cause tecniche: guardia di livello misurata ai confini (almeno
  2 ms), non su sillabe diverse entro 25 ms; Lineare e Burg confrontate su
  quattro identici intervalli intatti usando le vere ricostruzioni bidirezionali.
  Budget d'impatto 0,10 conservato; Burg deve superare le protezioni e, se
  Lineare e' ammissibile, ridurre il rischio stimato di almeno il 20%.
  Rimangono guardie per attacchi locali, banda alta, impulso, stabilita',
  accordo pesato per durata e decisione multicanale atomica. Nessun modello nuovo.
- Capability **click_auto_selector:3**; diagnostica bridge/rischio Burg e
  livello al confine aggiuntiva. Metodi manuali e policy di ammissione dei
  candidati invariati; proposte dubbie richiedono ancora revisione.
- Sulle stesse 145 regioni approvate: **115 applicate (53 Lineare, 62 Burg),
  30 conservate**, prima 75/70. PCM fuori regione esatto, durata e residuo
  verificati. Conteggi operativi, NON prova percettiva. Tutti i nove estratti
  votati sono ora sviluppo, inclusi quelli prima riservati.
- Release build PASS; **37/37 CTest, 118,22 s**, nessun salto, in
  build/rc3/listening_feedback/ctest.log. Regressioni aggiunte: variazione di
  sillaba lontana vs attacco al confine, Burg preferibile anche a Lineare
  gia' ammissibile, oltre stereo/rinuncia/None/durata/label gia' coperti.
  Audio pubblico: p/t/k intatti, tre mix rischiosi ancora rifiutati. Decoder
  feedback: sei controlli schema/identita'/scale e nessuna modifica ai voti.
- scripts/summarize_listening_feedback.py mantiene le preferenze fuori dal
  training. Generatore confronto esteso a rivisitare pochi estratti e
  riservare nuovi gruppi SHA, senza riscrivere studi o voti esistenti.
- **Checkpoint motore/binari: 7e58b3f7e554d76f790a6db0df99bb9fa069a7a0**.
  ZIP aggiornati in dist/rc3, SHA-256:
  - Standalone: **65e6084132d5a6525bb9995d023d933ccc0c6a9c78cd5b86c0f9a0aefda567f2**.
  - REAPER Beta: **023e62afab1b0c2c4bdcd459a039faf29b314ac0776821fbfccbce99133caf42**.
  Pacchetto estratto: sette suite GUI, 111 file/33 dipendenze PE PASS;
  installazioni indipendenti PASS, in listening_feedback/verify_studio.log
  e install_result.json. Dipendenze fissate, nessun nuovo download.
- REAPER reale dal nuovo ZIP: **31** controlli click/dialogo/None, **103**
  editing/TimeMap, **28** su copia vocale, tutti PASS nel solo **PID 36884**.
  Run rc3_feedback_pack_{mouth_retry,direct,voice}, audio/residuo verificati.
  Il vecchio PID 28992 non esponeva piu' finestre: prima inizializzazione
  rifiutata dal gate, nessun test avviato. Riavviata soltanto la stessa portable
  dopo controllo percorso/PID; nessuna nuova copia. Countdown reale **9,343 s**,
  un click normale su Still Evaluating abilitato, poi riuso del processo.
  Corretto verify_audio.py: la regione di Attenua e' quella del piano, non
  il solo insieme di campioni diversi dopo riparazione (Burg puo' ricostruirne
  alcuni esattamente). Verificatore passato su output precedente e nuovo;
  CTest pertinenti **4/4** dopo la correzione dell'harness; nessuna modifica
  al motore o ai pacchetti dopo 7e58b3f.
- Confronto cieco breve pronto: **listening_feedback/listening/ASCOLTA.html**,
  aperto da editor/Ascolta_RC3.cmd. Tre estratti votati rivisitati e due
  nuove registrazioni riservate, ordine A/B/C nuovo. Sui due nuovi gruppi:
  29/42 applicati, 13 conservati; nessuna conclusione percettiva automatica.
  **30 confronti PCM** fra pagina e due pacchetti, 40 link audio validi;
  voce nativa identica ai due backend sul piano singolo, residuo errore 0.0.
  Otto originali e voti immutati, sette artefatti RC2 immutati, nessun audio
  privato nei pacchetti: listening_feedback/delivery_result.json.

**Prossima azione:** ascolto dei cinque estratti da editor/Ascolta_RC3.cmd,
voto A/B/C ed Esporta risposte per valutare il nuovo Auto. Le applicazioni
sono provabili con editor/Prova_RC3.cmd e reaper/Prova_RC3.cmd. Nessun push,
release o aggiornamento RC2/ReaPack.
Qualita' percettiva del nuovo Auto ancora da ascoltare; Windows pulito,
DPI 125/150%, FX professionali e CI macOS/Linux del nuovo codice restano aperti.
Le sezioni seguenti descrivono checkpoint e pacchetti precedenti.

# NL Breath Click Studio — Auto e primo feedback percettivo, 25 ottobre 2026

Branch codex/breath-mouth-rc3, da 1133ef0. Primo ascolto dell'utente: Lineare
e Burg utili sui sei estratti; preferenza lieve e soggettiva per Lineare.
Auto meno convincente. Non e' una graduatoria generale ne' ground truth per evento.

Diagnosi: il precedente confronto aveva mask diverse: Auto 10/85 proposte
ammesse, quattro applicate; Lineare/Burg forzate su tutte le 85. A mask identica
il vecchio Auto applica 7/85 e rinuncia a 78. Oltre 0,25 ms usava subito Burg
con un gate di prevedibilita' molto stretto. Predittiva poteva inoltre usare
Lineare vicino ai bordi su intervalli cortissimi: ora quel fallback e' tolto,
con conservazione esplicita e motivo quando Burg manca di contesto.

Motore nel checkpoint **130d3e3**, seguito dall'allineamento finale della
diagnostica None/gain e del flag bypass REAPER in **d604ea9**.
Binari e due ZIP sperimentali correnti compilati da **d604ea953cb3da77b7494bdaf4274506ba4d7c8a**:
- Selettore condiviso v2: Lineare con verifica su campioni intatti adiacenti,
  impronta temporale relativa al contesto, indizi impulsivi, banda alta e
  cambio di livello; Burg quando giustificato da prevedibilita'/accordo.
  Nessun nuovo modello o libreria; stessi confini, niente gain aggiuntivo.
  Rinuncia atomica su tutti i canali quando non si giustifica una strategia.
- Diagnostica per click nel report edit/process e capability aggiuntive;
  nessuna metrica numerica presentata come qualita' percettiva.
- Auto/Lineare/Burg/Nessuna riparazione in GUI e REAPER, Undo/Redo e
  preferenze persistenti separate dalle label. None e' un bypass, non gain.
- Nuovo confronto cieco in build/rc3/auto_selection/listening/ASCOLTA.html,
  aperto da editor/Ascolta_RC3.cmd: sei estratti di sviluppo + tre da altre
  registrazioni flat, gruppi SHA distinti. Stesse 85/60 regioni per i tre
  metodi, sorgenti intatte, PCM esterno alle regioni e residuo verificati.
  A/B/C casuali, preferenze nel browser ed export JSON senza training.
  NON aprire CHIAVE_PRIVATA.json prima del voto se si vuole mantenere il cieco.
- A mask approvata comune: nuovo Auto 40/85 sui sei noti (vecchio 7), 35/60
  sui tre tenuti da parte (vecchio 5). Sono conteggi operativi, non accuracy
  o qualita'. Policy automatica reale ancora prudente: 75/85 in revisione,
  sette applicati e tre rinunce. Non equiparare la policy al confronto cieco.
- Release build; ultimo **37/37 CTest, 116,30 s**, nessun salto:
  build/rc3/auto_selection/ctest_final.log. Test aggiunti per entrambe le scelte Auto,
  None, identita' PCM, label e veri comandi GUI Undo/Redo.
- Registrazioni pubbliche gia' fissate: p/t/k senza campioni modificati;
  tre mix rischiosi ancora rifiutati. Nessun download o dato umano inventato.
  REAPER finale col backend estratto dal nuovo ZIP: **31 controlli**
  mouth/None/dialogo, **103** direct/TimeMap, **28** su copia di voce reale,
  tutti PASS nella singola portable PID 28992. Run rc3_auto_pack_{mouth,direct,voice}
  in build/reaper_sandbox/runs; log auto_selection/pack_*. La prima voice di
  sviluppo aveva usato ancora c9ff549: non contarla per il selettore nuovo.
- Pacchetti indipendenti in **dist/rc3/**, SHA-256:
  - Standalone: **30d49009f0adde01ec84a8059a7fd288231d4789637a89f32c013ec5469a00d4**.
  - REAPER Beta: **dd16a540b0ae523de55cc192015f881d6b36af28ed350285c9747eff95120685**.
  Pacchetto standalone estratto: sette suite GUI, 111 file/33 dipendenze PE,
  WAV/MP3/FLAC e codec MP3 opzionale PASS (auto_selection/verify_studio.log).
  Installazioni indipendenti PASS (install_result.json): tre modalita',
  audio/residuo, Fusion, installazione idempotente e rifiuto SHA errato.
  Dipendenze: 110 file fissati verificati, nessun download o sostituzione.
- **54 confronti PCM esatti** fra i nove estratti ciechi, tre metodi e i due
  backend distribuiti. REAPER coincide con entrambi sul piano singolo provato;
  residuo errore 0.0, audio conservato nelle rinunce. Sei originali con hash
  immutati, sette artefatti RC2 immutati, nessun audio privato nei pacchetti:
  auto_selection/delivery_result.json. Ordine cieco e preferenze non rigenerati.

**Prossima azione:** ascolto cieco dell'utente da editor/Ascolta_RC3.cmd:
Originale/A/B/C e Solo rimosso, poi Esporta risposte. Preferenze facoltative,
separate dalle etichette di rilevamento e non ammesse al training. Nessuna
conclusione percettiva automatica: saliva sovrapposta alla voce resta da
valutare. Windows pulito, DPI 125/150%, catene FX professionali e CI del nuovo
codice su macOS/Linux non verificati in questa fase. RC2/indice ReaPack/pubblico
invariati; nessuna stabile, nuova release o push. Le sezioni seguenti sono
storiche: i pacchetti e l'ascolto correnti sono quelli indicati sopra.

# NL Breath Click Studio — RC3 verso la stabile, 25 ottobre 2026

Strategia aggiornata: la prima 1.0 stabile deve includere respiri E click,
con qualita' confermata su voce reale. Nessuna stabile/tag/release RC3 da
pubblicare ora; RC2 e indice ReaPack pubblico invariati. Ramo
**codex/breath-mouth-rc3**, checkpoint precedente f2e8063.

## Consegna locale RC3 completata

Binari e due ZIP dal checkpoint **c9ff5492af4d737eaa4ec28c2df9d00421a5a3c0**.
Le successive correzioni riguardano solo harness/verificatori e documentazione,
senza modifiche ai sorgenti del motore o agli script REAPER distribuiti.

- ZIP in **dist/rc3/**, indipendenti; SHA-256:
  - Standalone: **66c3367aa91dd0f06dfebb9f3bbfea6d8e0aebc456815912053528220fce2e00**.
  - REAPER Beta: **24c2598c8931a48938af821e0b1de04b9e246d16bf1c54df5d2f32728581da51**.
  I sette artefatti locali RC2 sono byte-identici al prima. Nessun push,
  tag, release o aggiornamento ReaPack effettuati in questa missione.
- Build Release con provenienza c9ff549; **37/37 CTest, 115,97 s**, nessun
  salto: build/rc3/ctest_trial_final.log. Pacchetto estratto: sette suite GUI,
  111 file/33 dipendenze PE, WAV/MP3/FLAC e codec opzionale PASS in
  verify_standalone_trial_final.log. Installazioni indipendenti: PASS in
  install_trial_result.json, inclusi tre modi, residuo, Fusion, integrita',
  aggiornamenti idempotenti e rifiuto di SHA errato/file utente estranei.
- REAPER reale, stessa portable e stesso **PID 10760**: **103 controlli editing**,
  **26 click/dialogo Bordi** e **28 su copia di voce reale**. Run rispettivi:
  build/reaper_sandbox/runs/rc3_package_{direct,mouth,voice}_trial.
  Ogni run usa il backend estratto da ZIP REAPER. Countdown reale 9,094 s,
  una pressione normale su Still Evaluating abilitato; poi riuso senza attesa.
- Audio nativo sintetico/TimeMap PASS; residuo click errore **0.0**, PCM
  intatto quando Auto rinuncia. Voce reale: **12 confronti** (sei estratti per
  ciascun pacchetto) identici all'anteprima, e REAPER identico sul tratto
  provato: nove campioni modificati, residuo errore **0.0**, tre originali
  con SHA immutati. Rapporti real_voice_package_result.json e private_voice_trial/.
  Nessuna etichetta umana o conclusione di qualita' percettiva da questi numeri.
- Avvio e riuso launcher REAPER verificati nello stesso PID: launcher_trial_*.log.
  **editor/Ascolta_RC3.cmd** apre il confronto locale; **editor/Prova_RC3.cmd**
  e **reaper/Prova_RC3.cmd** restano gli avvii delle applicazioni sperimentali.

Regressioni del banco risolte durante la consegna: esteso il riconoscimento
PID+classe a TUTTI i test che usavano MainWindowHandle, anche impostazioni,
performance e workflow RC2. Un test distribuzione interpretava PCM16 come
float: riferimento click separato in Float32 con controllo esplicito del fmt;
non era un errore del motore. Un processo del primo test fallito bloccava il
link dell'EXE: chiusa soltanto quella finestra sintetica posseduta dal test,
poi rebuild riuscita. Nessun intervento su istanze professionali o originali.

**Prossima azione:** ascolto dell'utente da editor/Ascolta_RC3.cmd, distinguendo
saliva da mouse/tastiera. Indicare pochi punti in cui il click resta oppure
la voce viene alterata; usarli per miglioramenti DSP misurabili senza farli
diventare automaticamente training. AC-17 resta parziale: gli schiocchi
sovrapposti al parlato NON sono ancora dichiarati risolti. Windows pulito,
DPI 125/150% e catene FX professionali restano da collaudare prima della 1.0.

## Preparazione del checkpoint c9ff549

- Aggiornati AC-17/18 e uscita 1.0: click, tutela della voce e due installazioni
  indipendenti. macOS/Linux e denoise non bloccano la 1.0 Windows.
- Pacchetti locali RC3 predisposti con istruzioni d'ascolto e descrizioni
  coerenti; output separato dist/rc3, senza sovrascrivere manifest o ZIP RC2.
  Verificatori estesi alle tre modalita', impulso, residuo e backend REAPER
  estratto. Il test mouth_click ora rispetta davvero PackageDirectory.
- Release build eseguita. Primo CTest: 31/37, sei harness avevano scelto
  UAC Input Indicator anziche' l'editor. Causa osservata con EnumWindows.
  Corretto PID+classe condiviso in editor/test_window.ps1: ripetizione 6/6,
  poi **37/37 CTest, 116,06 s**, nessun salto, log ctest_trial_fixed.log.
- Su indicazione dell'utente: sei copie brevi da tre registrazioni flat,
  analisi e confronti in build/rc3/private_voice_trial/ASCOLTA.html.
  SHA originali invariati, durata/residuo/PCM esterno agli eventi e Auto
  preview/process identici. 85 proposte non annotate: Auto applica quattro
  microinterventi, rinuncia a sei ricostruzioni; gli altri restano da rivedere.
  Non e' una misura di precisione o qualita' della saliva. Lineare/Predittiva
  forzate disponibili per ascolto, senza generare training umano.
- Nuovo strumento riproducibile scripts/prepare_voice_trial.py: legge gli
  input senza modificarli, output solo sotto build, niente upload.

Preparazione sopra completata dalla consegna locale registrata all'inizio.

# NL Breath Click Studio — documentazione pubblica, 25 ottobre 2026

Seguito pubblico **a8db874f793cbd2d1a1fcdbc573eef2308307f78**: collegamento
prominente «Segnala un problema / Suggerisci una funzione» in README IT/EN,
guide e note RC2; descrizione dell'installazione semplificata. Cinque documenti
controllati (link locali, UTF-8 e diff --check); contenuti pubblicati confrontati
via API. Tag, asset e prerelease RC2 invariati. Nessuna build necessaria per
queste modifiche documentali. GitHub non consente Latest per una pre-release;
non modificata la classificazione solo per il riquadro laterale.

Pubblicato su main il commit di sola documentazione **70f016b3d16416ab9a50beb037bffe72051c5c54**,
figlio del precedente main pubblico 86a0f25. Il ramo privato resta
**codex/breath-mouth-rc3**; nessun sorgente RC3 promosso su main.

- README italiano/inglese con download diretti, scelta fra prodotti indipendenti,
  avvio rapido, licenza e assistenza. Guide pratiche standalone e REAPER/ReaPack;
  indice sviluppatori separato. Distinzione esplicita RC2/esperimenti click e
  Windows/applicazioni macOS-Linux non ancora disponibili.
- Note RC2 per utilizzatori unificate; dettagli tecnici conservati in
  docs/development/RC2_CHANGELOG.md. Istruzioni locali RC3 trasferite dalla
  guida pubblica a docs/RELEASE_1.0.0-rc.3.md, senza pubblicare quel file.
- About, homepage verso il download RC2 e topic aggiornati tramite API.
  Modificato soltanto il corpo della release esistente: tag, commit sorgente,
  stato prerelease e sette asset (ID, dimensioni e digest) invariati.
- Verifiche documentali: diff --check; 45 collegamenti interni senza errori;
  UTF-8; controllo albero/storia pubblica senza segnalazioni; confronto byte dei
  README pubblicati e GET anonime 200 su repository e release con testi nuovi.
  Rapporti locali in build/docs_publication/. Nessuna build o suite audio/GUI
  ripetuta: il compito riguarda solo documentazione, senza modifiche al motore.
- Checkpoint locale: docs: publish bilingual presentation and practical user guides
  (questo commit). Checkpoint motore precedente 37619a8 conservato.

Prossima azione sul motore: ascolto umano della RC3 sperimentale gia' pronta,
poi eventuali correzioni; nessuna nuova release RC3 pubblicata. Per riprendere
il lavoro tecnico usare il registro sottostante, senza rifare l'audit.

# NL Breath Click Studio — Breath & Mouth Engine, 25 ottobre 2026

## RC3 sperimentale locale pronta per ascolto

Branch **codex/breath-mouth-rc3**, da codex/reaper-integration c94ab1c.
Checkpoint motore **f3cfb1a**, confini/modalita' **be256c2**; questo checkpoint
conclude il launcher e l'inoltro nativo al singolo host. Non pubblicare la storia Git privata.
**Nessuna release/tag/binario RC3 pubblicati.** RC2/tag/7 asset immutati:
verifica reale API + due ZIP anonime in build/rc3/release_public_verification.json.

Tre modalita' respiri/click in standalone e REAPER, categorie/label separate,
lineare/Burg bidirezionale, Auto prudente e Originale/Elaborato/Solo rimosso.
Click a durata invariata, Attenua distinta da Ripara, Undo/Redo/persistenza.
Le label click non addestrano il calibratore respiri. Nessun modello/libreria nuova.
Auto verifica previsione sui campioni adiacenti e accordo bidirezionale; rinuncia
con report esplicito se rischiosa. Le alternative forzate richiedono ascolto.

Verifiche concluse, senza test obbligatori saltati:
- Release, diff --check, **37/37 CTest, 116,97 s**:
  build/rc3/ctest_delivery_final.log. GUI reale: tre modalita', edit, residuo,
  preview/export, Undo, salvataggio e confini a precisione di campione.
- REAPER **102 controlli editing**, **25 click/dialogo nativo**, **20 fasi
  mouse/tastiera**. Ultimi 102 + 25 sul medesimo **PID 35260** della singola
  portable: run rc3_native_direct_verified e rc3_native_mouth_verified. Le 20
  fasi input erano gia' PASS in rc3_host_gui_ready sul precedente PID 37712.
  Tutti sotto build/reaper_sandbox/runs. Audio TimeMap conservato delta **0.0**;
  residuo esatto, Attenua esatta e PCM originale bit-identico quando Auto rinuncia.
- Countdown reale precedentemente osservato: **9,39 s**, una normale pressione
  su Still Evaluating abilitato. Ultimi run gia' pronti: nessun dialogo presente.
  Ora host_ready controlla l'host reale prima di inoltrare qualsiasi script;
  il driver GUI richiede anche progetto/take/pannello pronti e ricontrolla il gate.
- CI motore/CLI/SDK **40178565586**, sorgente pubblico **b622804** sul solo ramo
  public/portability-ci: Windows **24/24**, macOS **23/23**, Linux **23/23**,
  piu' fixture pubbliche e consumer SDK indipendente, tutti PASS. Le successive
  correzioni GUI/harness Windows sono collaudate localmente; non sono GUI POSIX.
- Fixture pubbliche locali: p/t/k **0 campioni modificati automaticamente**.
  Tre attacchi di lingua, 6 proposte (5 incerte). Su tre mix artificiali di click
  reale e voce reale, lineare/Burg forzati peggiorano la MSE: Auto conserva il PCM.
  Fonti/licenze/SHA/metriche: tests/public_click_audio.py e build/rc3/public_audio.
  Confronti ascoltabili forzati in build/rc3/audition, con manifest e attribuzione.

Problemi intermedi risolti, da non occultare/ripetere:
- -nonewinst ha creato un secondo processo; il vecchio runner verificava il PID
  precedente. I vecchi run sono superati dai tre run vincolati al PID sopra.
  Gli host di test precedenti sono stati chiusi normalmente, salvando il
  progetto sintetico modificato nel suo percorso esistente. Il controller finale
  registra portable_dispatch.lua come azione nativa: WM_COMMAND sul preciso
  HWND/PID, richieste consumate una sola volta, nessun polling permanente o
  processo di ripiego. Protocollo 2, azione 53015, riuso finale PASS.
- Il writer JSON immutabile rifiutava host.json/ready.json gia' presenti:
  questi soli stati rigenerabili vengono ricreati; progetti/audio restano
  protetti. Corretto anche il binding null di File.Replace in PowerShell e
  differito il primo frame gfx per completare l'inizializzazione nativa.
- Un tentativo GUI e' stato differito per puntatore occupato; dopo la risposta
  dell'utente Mouse libero, ripetizione reale 20/20 PASS.
- Parser Bordi REAPER: due campi venivano letti come tre. Standalone: il dialogo
  inviava WM_QUIT chiudendo l'app. Corretti parser, ciclo modale e precisione;
  test reali aggiunti. Il driver REAPER ora ignora i campi nascosti e usa WM_GETTEXT.
- Benchmark sintetico esplicito separato dal criterio conservativo automatico;
  fixture/test e decisioni editoriali non diventano dati umani di training.

Prova: **editor/Prova_RC3.cmd** (preferenze isolate) e **reaper/Prova_RC3.cmd**
(stessa portable, sorgente RC3, progetto separato). Apertura stabile e secondo avvio che riusa il pannello verificati
con il controller definitivo (build/rc3/launcher_final*.log). Nessun audio privato, copia portable o backup massivo creato.
Provenienza dei binari in build/rc3/capabilities.json; metadato del checkpoint
aggiornato e verificato prima della consegna.
Prossima azione: ascolto dell'utente su copie di schiocchi naturali nel parlato,
con Originale/Elaborato/Solo rimosso e confronto dei metodi, prima di una release.
Non ripetere audit RC2 o test gia' passati senza una regressione concreta.

Limiti reali: nessuna prova percettiva professionale/corpus annotato di saliva
naturale, Windows veramente pulito e catene FX complesse. GUI standalone POSIX
ancora assente; adapter host macOS Accessibility non collaudato, X11 si ferma
sul dialogo se non puo' provare lo stato del pulsante; Wayland richiede adapter.
Nessuna dichiarazione 1.0 stabile, accuratezza o miglioramento percettivo.

## Stato precedente RC2 (storico)


# NL Breath Click Studio — stato al 25 ottobre 2026

Branch locale: **codex/reaper-integration**. Non pubblicarne la storia privata.
Checkpoint: ecb7a71 (riordino), 1c8d115 (nome/Informazioni), 0e5bb15
(distribuzioni indipendenti), 003724c (SDK/port iniziale), **3de8f1a**
(portabilita' verificata e calibratore). Branch precedenti
e originale P1 conservati; nessun force push.

## Distribuzione effettivamente pubblicata

https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.0-rc.2

Tag annotato immutabile: **2a4bd436af2b8e9ccf4b66883e53b75289afb389**.
Due ZIP indipendenti: Windows Standalone e REAPER Windows Beta. MPL-2.0.
Sette asset: due ZIP, due SHA, runtime-release.json, index.xml, SHA256SUMS.
Digest GitHub verificati uguali ai locali. Non rigenerare/sostituire gli asset
dal main successivo. Versione e provenienza esposte da CLI capabilities.
Pesi Respiro-en generali MIT soltanto, ONNX CPU, attribuzioni complete,
sorgenti LAME LGPL e CRT Microsoft previsti per distribuzione inclusi.

Indice ReaPack pubblico:
https://raw.githubusercontent.com/Nicotina4ever/NL-Breath-Click-AI/main/index.xml

ReaPack installa gli script del commit immutabile, checksum multihash 1220.
Primo uso: download HTTPS dello ZIP REAPER, verifica SHA e singoli payload,
installazione asincrona del solo backend in runtime/1.0.0-rc.2.
Nessuna standalone, Python o copia REAPER richiesti da questo prodotto.
Installer idempotente e conservativo con modifiche/file utente non gestiti.

## Verifiche realmente eseguite

- Release da export pubblico pulito, senza header di pesi privati:
  **33/33 CTest PASS, 119,32 s**, nessun salto (sorgenti del tag).
- Standalone estratta: **110 file / 33 dipendenze PE**, sette suite GUI,
  WAV/MP3/FLAC e MP3 opzionale presente/assente PASS.
- ZIP indipendenti: PATH/profili isolati, DSP/Fusion/edit, durata, SHA originali
  e provenienza PASS. Primo uso offline, SHA errato e file utente protetti PASS.
- ZIP REAPER nella portable: **103 controlli nativi PASS**, PCM delta **0.0**.
- ReaPack ufficiale reale nella stessa portable: installazione indice/registry,
  download anonimo HTTPS verificato e **1013 heartbeat** PASS. Risincronizzazione
  su nuova istanza PASS; successivo editing/audio **103 controlli, delta 0.0**.
- SDK installato: consumer C++ Windows indipendente PASS, nessun header privato.
- Sviluppo successivo: **35/35 CTest Windows finali PASS, 123,62 s**, nessun
  salto; cinque regressioni mirate del fingerprint PCM gia' PASS.
- CI ospitata **40144002673**, commit **86a0f256e695b8c5740f3ffd60e6914d3432f9c5**:
  **Windows 22/22**, **macOS 21/21**, **Linux 21/21**, nessun test saltato.
  Tutti e tre: AI/Fusion reali, codec, learning, bridge e consumer SDK PASS.
  I passi di installazione dipendenze riservati ad altri OS sono condizionali;
  non sono test omessi.

I fallimenti intermedi non vanno occultati: i primi test GUI avviati in contesto
limitato non vedevano le finestre (ripetuti con successo sul desktop interattivo).
Il harness ReaPack aveva confronto slash errato e sincronizzazione rientrante
con Transaction report aperto: corrette fasi seriali su processi distinti.
La prima CI ha trovato un helper CLI Win32 e include cstring mancante; la
seconda ha eseguito AI/Fusion su POSIX ma trovato fingerprint PCM non portato.
Correzione OpenSSL e identita' PCM attesa comune aggiunte e verificate verdi.

## Motore condiviso e portabilita'

CMake SDK: find_package(NLBreathClick 1), NL::BreathClickEngine.
CLI JSON nl.breathclick.cli versione 1; EditPlan 2 e campioni originali stabili.
Core/StudioEngine unici, GUI e adapter separati. Nessuna suite completa avviata.
Override di processo opzionali NL_AUDIO_ENGINE, NL_AUDIO_RUNTIME_DIR,
NL_AUDIO_MODEL_DIR: nessuna dipendenza reciproca obbligatoria dei due prodotti.

Loader nativi Win/POSIX, percorsi Unicode, OpenSSL >=3 per hash POSIX,
LAME di sistema POSIX; Windows conserva BCrypt e worker PowerShell.
Worker POSIX Python 3 solo stdlib, schema job 1, annullamento del solo figlio,
result atomico e stessi comandi CLI. GUI completa rimane Win32.
CI Linux/macOS/Windows headless con inferenza AI reale da artefatti pubblici
SHA-pinned; nessuna falsa promozione di GUI o REAPER nativo POSIX.
Qt 6 Widgets valutato per il frontend futuro, non installato/distribuito.

## Workspace e ripresa

Una sola portable: build/reaper_sandbox/portable. Progetto demo attivo e media:
build/reaper_sandbox/runs/direct_10. Launcher reaper/Apri_NL_Breath_Click_Studio.cmd
preferisce il pannello release realmente installato via ReaPack.
Non rimuovere direct_10 o i suoi media. Non toccare REAPER professionale,
materiale_flat, AI_Fiati/_lavoro/modello, configurazioni globali o Git gestita
del workspace. Tre header legacy privati e pesi esterni sono intatti/ignorati.

Riordino precedente: 3,57 GiB recuperati; archivio incerto 32.360.165 byte,
manifest da eliminare/BreathClick/2026-10-24_cleanup/MANIFEST.json.
Questa missione: rimossi **441.893.283 byte** di output propri rigenerabili
(export/build pulito, estrazioni ZIP, SDK di prova, run sintetici e vecchia ZIP
locale sostituita). Rapporti metrici conservati in build/release_validation;
i percorsi delle fixture rimosse nei report rappresentano misure storiche.
Restano build incrementale, due ZIP pubblicate e portable/ReaPack/demo uniche.

## Prossima azione concreta / limiti

**Main pubblico 86a0f256e695b8c5740f3ffd60e6914d3432f9c5** aggiornato fast-forward
dopo CI verde; sette digest asset ricontrollati. Tag RC2 invariato.
Log locali: portable_pcm_ctest_final.log, ci_final.json e ci_<job>.log.
Rapporti release_offline/reapack/resync/audio preservati nella stessa cartella.
Launcher finale PASS: pannello release visibile, secondo avvio riusa PID 27972
(istanza aperta alla consegna). Non avviare test mentre l'utente usa la portable.

Prossima azione: breve collaudo umano docs/TESTING.md; per la portabilita'
successiva verificare l'adapter in REAPER nativo macOS/Linux e realizzare il
frontend comune rispettando la parita' funzionale. Nessuna nuova release
macOS/Linux viene promessa dal tag Windows attuale.

Limiti umani: Windows realmente pulito senza toolchain, ascolto professionale,
catene FX complesse, temi/DPI. Niente dichiarazione 1.0 stabile o miglioramenti
di accuratezza. GUI multipiattaforma ancora da implementare; adapter REAPER POSIX
adattato nel sorgente ma ancora da collaudare sui rispettivi host.
