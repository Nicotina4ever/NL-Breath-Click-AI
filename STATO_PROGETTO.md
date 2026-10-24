# NL Breath Click Studio - stato al 25 ottobre 2026

Branch attivo: codex/reaper-integration. Checkpoint pulizia sorgente
**ecb7a71**, precedente editing diretto 8ebe05a conservato.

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
  Entrata: reaper/Apri_NL_Breath_Click_Studio.cmd, demo sintetica direct_10 conservata.

Report correnti: build/workspace_cleanup; output ingombranti delle verifiche
rimossi dopo i controlli, conservati risultati/log sintetici. Vecchi report
cancellati non sono dichiarati ancora disponibili. Python training/ONNX/test
importabile dopo la rimozione dei due pacchetti non usati.

## Pubblicazione e nome definitivo completati

GitHub main verificato: **fc82a45fb1ff8c8e7332cab3db9c0e053a1a27d4** (public/main).
Prima pubblicazione MPL: **47f4f09**; checkpoint locale licenza: **5815579**.
Nessun force, tag, binario o antenato privato pubblicato. Licenza definitiva
MPL-2.0, attribuzioni e licenze terze parti conservate.

Nome visibile: **NL Breath Click Studio**, inclusi GUI, REAPER, CLI, report,
risorse Windows, guide, launcher e pacchetto. Informazioni mostra versione,
Nicola Lanci Voice Over, info@nicolalanci.com e www.nicolalanci.com;
pulsanti aprono email/sito soltanto su richiesta dell'utente. In REAPER Esc
chiude Informazioni senza perdere la selezione. Undo riconosce anche le
etichette precedenti; identificatori dei progetti e percorsi dei media sono
compatibili con le sessioni esistenti.

Verifiche finali effettivamente eseguite:
- Build Release PASS; **33/33 CTest**, zero salti, **115,39 s**.
- Finestra Informazioni standalone reale: nome, autore, versione e pulsanti.
- Singola portable REAPER **7.82**: **102 controlli PASS**, inclusi Informazioni,
  ritorno alla regione, tre dimezzamenti cumulativi, sync, Undo/Redo e FX.
  PCM conservato e successivo: differenza massima **0.0**.
- ZIP: manifest/hash e dipendenze PE **109 file / 33 dipendenze PASS**.
  I test completi precedenti dell'estratto non sono stati ripetuti: questa
  verifica del nuovo ZIP e' statica; GUI/audio coperti sulla build finale.
- Gate pubblico: 287 file, tre commit, nessun contenuto escluso rilevato.
- Launcher visibile PASS, PID **39860**: stessa portable e demo direct_10,
  pannello **NL Breath Click Studio - REAPER preview**.

Pacchetto: `dist/NL_Breath_Click_Studio_1.0.0-rc.2.zip`, **20.164.756 byte**,
SHA-256 **1d9123be465f5cce85db3e5a6e20d60af10eea09721a0ab13e5634d1fed5b709**.
La candidate con il vecchio nome e' stata rimossa dopo verifica della nuova;
nessun binario e' stato caricato su GitHub.

Spazio: **24.034.023 byte / 1.154 file** di bytecode Python rimossi; nessun
nuovo archivio o backup. Output sintetico del nuovo collaudo rimosso dopo
aver conservato report e metriche (non sono piu' disponibili quei WAV).
`verify_release.ps1` ora applica KeepTemp: pulizia automatica dopo successo,
con perimetro verificato; su errore conserva le prove per la diagnosi.
Originali, dataset, modelli, dipendenze usate, demo utente e singola portable
preservati. La Git del workspace gestita dall'ambiente resta intatta.

Misure per cartella/file: build/workspace_cleanup/space_audit.json e
space_final.json. Test: branding_ctest_final.log, branding_reaper_result.json,
branding_reaper_audio_validation.json, branding_package_static.log;
report del run sintetico conservati senza i suoi file rigenerabili.

Prossima azione: collaudo percettivo dell'utente su copie di voce e Windows
pulito; DPI/temi e catene FX complesse restano da valutare. Il pacchetto resta
**release candidate**, senza dichiarare la 1.0 finale.
Avvio prova: `reaper/Apri_NL_Breath_Click_Studio.cmd`; nessuna seconda portable.
