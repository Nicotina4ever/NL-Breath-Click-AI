# NL Breath Click Studio — RC3 verso la stabile, 25 ottobre 2026

Strategia aggiornata: la prima 1.0 stabile deve includere respiri E click,
con qualita' confermata su voce reale. Nessuna stabile/tag/release RC3 da
pubblicare ora; RC2 e indice ReaPack pubblico invariati. Ramo
**codex/breath-mouth-rc3**, checkpoint precedente f2e8063.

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

Prossima azione: timbrare questo checkpoint nei binari, confezionare i due
ZIP RC3 e collaudare estratti/GUI/REAPER nella stessa portable. Poi ascolto
dell'utente su schiocchi naturali e voce prima di qualsiasi stabile.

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
