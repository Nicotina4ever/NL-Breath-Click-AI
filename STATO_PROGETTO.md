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
