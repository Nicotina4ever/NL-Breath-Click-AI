# NL Breath Click Studio — Breath & Mouth Engine, 25 ottobre 2026

## Checkpoint RC3 sperimentale locale

Branch **codex/breath-mouth-rc3**, derivato da codex/reaper-integration c94ab1c;
modifiche della sessione precedente conservate. Non pubblicare la storia privata.
RC2 pubblica/tag/7 asset verificati realmente via API e download anonimo:
immutati, due ZIP scaricabili. Report build/rc3/release_public_verification.json.
**Non pubblicare RC3, tag o binari prima dell'ascolto dell'utente.**

Completati: tre modalita' respiri/click, DSP distinto, riparazione lineare/Burg,
Auto con rinuncia su contesto imprevedibile, residuo su campioni originali,
Undo/Redo, etichette tipizzate persistenti e separazione dal calibratore respiri.
Attenua e Ripara click distinti; comandi globali di durata lasciano intatti i click.
Nessuna nuova libreria/modello AI. Timeline/FX/take usano il motore esistente.

Verifiche eseguite (nessun salto):
- Release incrementale, git diff --check, **37/37 CTest, 117,10 s**;
  build/rc3/ctest_delivery.log. GUI standalone reale verifica tutte e tre le
  modalita', preview/export, Originale/Elaborato/Solo rimosso e Undo.
- REAPER rc3_direct: **103 controlli**, audio conservato delta **0.0**;
  rc3_gui: **20 fasi mouse/tastiera** PASS. Countdown reale osservato,
  attesa **9,39 s**, una pressione normale sul pulsante abilitato.
- REAPER rc3_delivery: **23 controlli** su tre modalita', apprendimento,
  riparazione/rinuncia/Attenua, A/B/residuo, Undo/Redo e riapertura;
  durata 96000 frame, residuo e gain error **0.0**, esterno invariato.
  Stesso PID portable 11960, nessuna seconda copia/runtime/track/take.
- Fixtures pubbliche locali: p/t/k **0 campioni modificati automaticamente**;
  click di lingua reali raggruppati in 3 attacchi, 6 proposte (5 incerte).
  Tre mix artificiali di click reale su voce reale: lineare/Burg forzati
  peggiorano la MSE rispetto all'originale; Auto rinuncia, PCM identico.
  Nessuna affermazione di qualita' percettiva o accuratezza su saliva naturale.
  Fonti/licenze/SHA e misure: tests/public_click_audio.py e build/rc3/public_audio.

Fallimenti intermedi risolti: il vecchio test di ricostruzione forzava tutte
le proposte automatiche, incompatibile con la nuova prudenza; ora confronta
esplicitamente i click sintetici noti con metodo predittivo, stessi limiti.
Il confronto su voce reale ha motivato il gate di rinuncia (test stereo/batch).
Le label del harness restano dati di test isolati, non annotazioni umane.

Prova locale: editor/Prova_RC3.cmd (preferenze isolate), reaper/Prova_RC3.cmd
(unica portable, pannello sorgente RC3 e progetto separato, riavvio idempotente).
Progetto demo in build/reaper_sandbox/experimental, senza copie di media privati.
Build corrente identificata provvisoriamente uncommitted-rc3; dopo il commit
aggiornare BC_SOURCE_COMMIT e verificare capabilities. CI RC3 ancora da eseguire.

Prossima azione: checkpoint locale, CI headless sui tre OS se disponibile,
poi consegna per ascolto umano di schiocchi veri sovrapposti al parlato.
Non ripetere audit RC2 o i test GUI gia' passati senza una regressione concreta.
Restano: ascolto professionale/corpus annotato, Windows realmente pulito,
GUI/host REAPER nativi macOS/Linux. Gate Windows reale verificato; adapter
macOS Accessibility non collaudato, X11 fallisce esplicitamente sul dialogo
se non puo' dimostrare l'abilitazione del pulsante; Wayland non implementato.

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
