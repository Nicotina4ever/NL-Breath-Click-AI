# REAPER - continuita' del lavoro

Editing diretto 0.2 completato sul branch codex/reaper-integration:
checkpoint 5660823 e 8ebe05a. Interventi singoli sulla stessa take, TimeMap
cumulativa, Compatta/Sync, bordi waveform, etichette e calibratore condiviso.

Dopo la pulizia: runner direct_12 PASS (media sintetici rimossi dopo verifica), 100 controlli REAPER reali e PCM
conservato delta 0.0; verifiche finali della sessione in STATO_PROGETTO.md.
La GUI precedente direct_gui_08 era passata con 20 azioni mouse/tastiera.
I vecchi report rigenerabili sono stati eliminati su richiesta: questi sono
risultati storici registrati, non file che si dichiara ancora presenti.

Una sola portable/profilo in build/reaper_sandbox/portable. Il launcher usa
build/reaper_sandbox/preview.json. Non duplicare runtime per un nuovo run.
Il run direct_10 conserva la demo attiva. La precedente integration_05 e
recovery utente sono ora in da eliminare/BreathClick/2026-10-24_cleanup/
recupero_REAPER, con SHA e istruzioni per ripristinare entrambe le directory.
Non rimuovere media senza verificarne i riferimenti nei RPP e nei metadati.

P1 e la sua vecchia UI sono recuperabili nel branch congelato, senza un'altra
copia fisica. Il pannello attuale usa ancora lo snapshot/preflight condiviso
bcnext_core.lua; non eliminarlo perche' il nome e' storico.

Istruzioni utente: ../reaper/LEGGIMI.txt. Test/limiti: TESTING.md.
Prossimo: collaudo della voce e delle catene FX reali su copie.
