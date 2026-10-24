# Studio V1 — registro tecnico, 2026-10-23

Branch `codex/studio-v1`, base `86f9bda`. Nessun push, REAPER non avviato.

2026-10-24: sviluppo RC2 dal checkpoint `08585f6`; registro corrente in
`RC2_PROGRESS.md`, missione in `MISSION_RC2.md`. La cronologia RC1 qui sotto
resta conservata; non ripetere la presa in carico.

## Baseline e rilevamento locale

Build Release e baseline desktop: 26/26 test in 69,23 s. ZIP originale
verificato (33 file / 33 dipendenze PE, GUI con/senza LAME, CLI selftest).
I sei fallimenti GUI del primo tentativo nel sandbox non si riproducono sul
desktop. Log conservati in `build/*ctest.log`.

Anteprima: worker unico con snapshot immutabile, debounce 220 ms,
cancellazione cooperativa per frame/blocco/candidato, ultima richiesta valida,
join alla chiusura. La GUI non attende l'analisi. Cache delle feature per frame
in memoria per la vita del dialogo, indipendente da soglia/sensibilita';
confronto esatto dei campioni, FFT/hop/sample rate prima del riuso. Non scrive
audio o cache su disco. Non riusa punteggi dipendenti dalla sensibilita'.

Confronto Prima/Dopo circoscritto alla finestra; preset e Predefiniti ora
programmano l'aggiornamento. Ascolto Prima dell'originale e Dopo delle proposte
DSP con attenuazione/riparazione correnti. Questa e' l'anteprima DSP locale:
non e' l'anteprima finale di Taglia/Dimezza, disponibile dal workflow principale.

Verifica: Release, **27/27 CTest in 72,64 s**; equivalenza cache/fresco,
invalidazione su edit/hop, cancellazione, 100 richieste rapide, ultima
generazione, distruzione durante il lavoro. GUI: 100 cambi in **310 ms**;
ridisegno 600 regioni **6,23 ms**. Non sono misure percettive o FPS audio.

## Checkpoint della ripresa (registro storico)

Ripresa verificata: Release, **28/28 CTest desktop in 83,62 s**; primo tentativo
27/28 per fixture densa con eventi non approvati, corretta usando le proposte
incluse della standalone. Nessuna asserzione indebolita. Checkpoint comprende:
split per impronta PCM, filtri etichette umane, soglia su training; scrittura
atomica profilo/preset/sessione/progetto; generazioni immutabili di sessione;
caricamento progetto preparato prima di sostituire il lavoro; JSON incompleto
rifiutato; hash sorgente verificato; conflitti molti-a-uno preservati; perdita
capture chiude il drag; Undo/Redo ed audio esportabile testati con 600 regioni.
Ripristino di sessione distinto dall'editing umano per mantenere la provenienza.
Il test progetto ora mantiene le asserzioni anche in Release.

I punti sottostanti descrivono i difetti trovati allora. Sono stati corretti nei
macro-traguardi successivi descritti sotto; non costituiscono lavoro residuo.

- Apprendimento: soglia attualmente ottimizzata sulla validazione; baseline
  erroneamente chiamata modello generale, raccolta non filtra trainingEligible,
  GUI raccoglie potenzialmente due volte la traccia attiva. Correggere e testare.
- Persistenza/workflow: scrittura sessioni/preset/profilo non atomica;
  impostazioni avanzate GUI non passate tutte al motore Studio, solo soglia e
  sensibilita'; impostazioni progetto incomplete. Correggere errori e roundtrip.
- Riconciliazione: mostrare conflitti anche dopo l'aggiornamento della barra
  stato; verificare molti-a-uno e conservazione delle modifiche ai confini.
- Build pulita: test con path fisso `build` da rendere parametrizzabili;
  dipendenze con impronta verificabile, nessun download. Test mancanti non verdi.
- Release candidate distinta, verifica ZIP con PATH/AppData isolati, matrice
  acceptance aggiornata e collaudo breve per Windows pulito/ascolto umano.

La versione finale 1.0 non e' dichiarata. Nessun miglioramento di accuratezza
e' stato misurato su dati validati; ONNX e dati di training intatti.

## Completamento funzionale verificato

Release + **28/28 CTest desktop in 74,86 s**, log `build/workflow-ctest.log`.
Impostazioni DSP condivise fra preset, progetto, sessione e motore; equivalenza
di proposte e confini fra analisi core e Studio su quattro assetti differenti.
Click distinti dai respiri, riparazione/attenuazione per regione passate al piano;
guadagno e fade del documento conservati e applicati allo stesso audio esportato.
Piani/report scritti atomicamente, sorgenti protette anche tramite alias di percorso.
Con Attenua i metadati dipendenti dai campioni restano quando la timeline e' invariata.

Calibratore: validazione misura il filtro realmente applicabile alle proposte;
nessun recupero fittizio dei respiri mancati. Miss e falsi positivi separati.
Solo label umane verificate anche nell'export correzioni; esclusioni editoriali
e harness esclusi. Profili preesistenti con validazione contaminata rifiutati
senza modificarli. Nessun fine-tuning ONNX.

Comandi multi-regione atomici nella cronologia; il journal segue Undo/Redo;
gruppi di operazioni audio e cancellazione della transazione ripristinano i
campioni. Il drag riusa lo snapshot di cronologia e rinvia render/autosave;
autosave ripetuto solo quando ci sono modifiche nuove. Conflitti preservati
e conteggi conservati nella barra di stato. Prossimo: build separata e RC.

## Preparazione release candidate

Versione GUI/CLI/PE unificata a **1.0.0-rc.1**. Dipendenze esterne fissate in
`DEPENDENCIES.lock.json`: 111 file verificati, nessuna sostituzione/download.
Test con binari espliciti; review/batch generano fixture sintetiche se quelle
private non sono disponibili; nessun SKIP puo' risultare PASS di release.
Nuovo test nativo su WAV/MP3/FLAC stereo e session/export; suite **29/29 in
73,74 s** (`build/rc-final-ctest.log`). Ridisegno 600 regioni 5,79 ms;
100 richieste GUI 364 ms. Il primo avvio del nuovo test ha evidenziato il path
moduli del Python incorporato, corretto prima della suite finale.

Prossimo: commit RC, archivio sorgente separato, build/test con dipendenze
condivise in sola lettura e fixture vuote, poi package/verify con PATH e AppData
isolati. `BUILDING.md` contiene i comandi; `COLLAUDO_RC.md` solo prove umane.

Commit `6d70e46`: archivio sorgente distinto, build Release nuova e 29/29 test
in 75,31 s, usando fixture sintetiche sostitutive. Windows 11 Enterprise
10.0.26300, Core Ultra 5 245K (14 core), monitor 2560x1440, DPI 96;
MSVC 19.44.35229.0 / SDK 10.0.26100 / CMake 3.28.6. Ridisegno 600 regioni
5,18 ms; 100 cambi 304 ms. Non e' Windows pulito senza Visual Studio.

Verifica del primo ZIP: workflow CLI/audio e assenza LAME passati, poi errore
di salvataggio progetto nei percorsi profondi della cartella di estrazione.
Correzione in corso: path estesi Windows nelle scritture atomiche e letture
di sessione/progetto, snapshot con nomi compatti, test oltre MAX_PATH passato.
Corrette anche due warning della build pulita (include concatenati e literal
int assegnato a optional<float> nella fixture). Necessaria nuova verifica
completa prima di consegnare il pacchetto.

Percorsi lunghi: prova >260 caratteri passata, anche save/reload sessione.
Suite dopo il fix: 29/29 in 74,46 s. Ulteriore verifica del trasporto ha trovato
coordinate originali usate per l'audio accorciato: A/B, avvio su selezione,
stop e follow ora passano attraverso la TimeMap. Provata la corrispondenza
dopo Taglia+Dimezza e il salto di un intervallo rimosso; audio reale resta
nel collaudo umano. In corso suite finale, poi nuovo archivio sorgente e ZIP.

Suite finale delle correzioni: **29/29 in 73,70 s**, nessun salto; log
`build/transport-ctest.log`.

## Chiusura tecnica della RC

Commit binari `b100a2424b91609e9dbf64cc7f34182b01be588c`. Archivio Git nuovo,
build Release da zero senza warning, 29/29 CTest desktop in **74,88 s**, nessun
test saltato. Nessun dato privato nel checkout; dipendenze esterne condivise,
111 hash conformi. Ridisegno 600 regioni **5,50 ms**, 100 cambi **300 ms**.
Log finali `build/clean-configure.log`, `clean-build.log`, `clean-ctest.log`.
I log della prima build/ZIP sono conservati separatamente come
`build/clean-ctest-6d70e46.log` e `build/verify-rc-first-attempt.log`.

Nuovo ZIP **verificato completamente**: 38 file, 33 dipendenze PE, manifest e
versioni coerenti. PATH Windows e AppData/TEMP isolati, GUI/CLI presenti e
codec assente. Pipeline/edit/review/batch e import/export WAV/MP3/FLAC stereo
sintetici; MP3 senza encoder rifiutato senza produrre audio parziale.
Sei suite GUI eseguite sui binari estratti: progetto, workflow, interazione
(41/41), impostazioni, performance, eventi numerosi. **5,26 ms/ridisegno**,
100 cambi **312 ms**. Log `build/verify-rc.log`, nessun errore residuo.

ZIP: `dist/BreathClickStudio_1.0.0-rc.1.zip`, 19.782.211 byte;
SHA-256 `39929691dfbf8b77877855e0ed05d118eed6680a20043707f629757f4f6a5651`.
Baseline 0.2.1 invariata, vecchio tentativo RC in dist/history.
Ultima correzione solo agli strumenti: default di verify_dependencies risolto
dopo param per Windows PowerShell 5.1, verifica senza argomenti 111/111 passata.
Nessuna variazione dei binari distribuiti. Dettagli in `RELEASE_VALIDATION.md`.

Prossima azione: `COLLAUDO_RC.md` su ambiente e voci reali, senza ripetere
l'audit o i test tecnici gia' eseguiti. Windows pulito/DPI/temi/uscita audio e
calibratore con due registrazioni umane restano aperti. **Non e' 1.0 finale**.
