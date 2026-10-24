# BreathClick - stato dopo pulizia, 24 ottobre 2026

Branch attivo: codex/reaper-integration. Checkpoint sorgente finale da
registrare dopo commit; precedente editing diretto 8ebe05a conservato.

## Risultato

Occupazione netta ridotta di 3,830,226,184 byte (**3,57 GiB**),
escludendo la Git del workspace gestita dall'ambiente e lasciata intatta.
Eliminati vecchi build/stage/cache/log, beta/RC1, quattro portable obsolete,
sei export fisici GitHub, quattro bundle gia' presenti nella storia canonica,
otto tag obsoleti i cui commit restano raggiungibili, Torch/Torchaudio inutilizzati.
Una sola portable, un solo progetto demo attivo e una ZIP RC2 corrente.

Archiviati senza copie **32.360.165 byte**: sonda respiro_probe.py e precedente
prova utente REAPER (recovery + integration_05). Manifest con SHA e ripristino:
`da eliminare/BreathClick/2026-10-24_cleanup/MANIFEST.json`; ripristinare entrambe
le directory REAPER prima di riaprire la recovery. Patch, due revisioni P1 e
vecchi collaudi professionali incerti rimangono nell'archivio esistente.
Residuo non rimosso: database Waves del vecchio probe_01 ancora in uso;
non chiudere processi estranei per forzarne la cancellazione.

## Codice e verifiche

P1 UI/mock/media superati eliminati; branch P1 preservato. Core, StudioEngine
e adapter corrente separati. Coefficienti legacy locali intatti e ignorati,
abilitabili con BC_PRIVATE_MODEL_DIR; sei score finiti nella prova privata,
null esplicito nella pubblica. Test senza fixture private implicite.
Dipendenze: 107 sorgenti vendorizzati + tre artefatti esterni, hash 110/110.
Guide consolidate; Clean preserva portable/dati senza archiviare build;
packager sostituisce lo ZIP atomicamente senza history e include sorgenti LAME.

- Release workspace PASS; **33/33 CTest**, nessun salto, 110,27 s.
- Checkout pubblico senza pesi privati: Release PASS, **33/33**, 111,78 s.
- REAPER reale: **100 controlli PASS**, tre Dimezza, sync, FX, trim/rate,
  Undo/Redo/riapertura; PCM conservato delta **0.0**.
- ZIP finale estratto: **109 file / 33 dipendenze PE**, sette suite GUI,
  audio WAV/MP3/FLAC, encoder presente/assente PASS. Nessuna prova percettiva.
- Protezioni: 208 file verificati invariati e tre header privati identici.
- Launcher due avvii: stessa istanza PID 34128, pannello visibile.
  Entrata: reaper/Apri_BreathClick_Prova.cmd, demo sintetica direct_10 conservata.

Report correnti: build/workspace_cleanup; output ingombranti delle verifiche
rimossi dopo i controlli, conservati risultati/log sintetici. Vecchi report
cancellati non sono dichiarati ancora disponibili. Python training/ONNX/test
importabile dopo la rimozione dei due pacchetti non usati.

## Pubblicazione pronta, in attesa dell'unica autorizzazione

Ramo public/main: **5b47a75ce04c9258ace21b994dea198a798e34a9**, 287 file, 4.135.238 byte di blob,
due soli commit (README remoto originale + sorgente corrente). Nessun antenato
privato, audio, peso personale, modello ONNX, DLL, cache o vecchio output.
Licenza MIT proposta per il codice; licenze terze parti separate.
Remoto main riconfermato 6e65433. Nessun push eseguito. Dettagli in docs/GITHUB.md.
ZIP locale corrente: BreathClickStudio_1.0.0-rc.2.zip, 20158943 byte,
SHA-256 **d6ccd0ed8226c07ecff2ed391eac3741f22d4878126a7569bb988c5b1e0e442d**, BUILD_INFO riferisce il commit pubblico sopra.

Prossimo: autorizzazione al solo push public/main -> origin/main con MIT,
senza force/tag/altri branch; ricontrollare il remoto prima dell'azione.
Restano ascolto professionale su copie di voce, Windows pulito, DPI/temi e
catene FX complesse; non dichiarare la 1.0 finale prima di quei collaudi.
