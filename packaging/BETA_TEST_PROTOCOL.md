# Protocollo beta — BreathClick Studio 1.0.0-rc.1

Scopo: verificare l'uso quotidiano professionale della release candidata e
raccogliere prove riproducibili. Non è un test di laboratorio esaustivo e non
sostituisce il giudizio d'ascolto.

## 0. Preparazione

- Usare una cartella di lavoro dedicata, con copie dei WAV da trattare.
- Conservare gli originali in sola lettura e calcolarne l'hash SHA-256 prima e
  dopo ogni prova.
- Non usare REAPER, plugin o strumenti esterni durante il collaudo.
- Annotare versione, hash del pacchetto, sistema operativo e scheda audio.
- Salvare sessioni e report in una sottocartella `evidence\`.

## 1. Installazione e avvio

- [ ] Estrarre il pacchetto in una cartella nuova.
- [ ] Verificare lo SHA-256 con `BreathClickStudio_1.0.0-rc.1.zip.sha256`.
- [ ] Avviare `bc_studio.exe`: finestra visibile, nessun errore.
- [ ] Eseguire `bc_studio_cli.exe selftest`: esito OK.
- [ ] Verificare che `bc_studio_cli.exe --help` non richieda Python o REAPER.
- [ ] Chiudere e riavviare: nessun file residuo obbligatorio nella cartella
      dell'applicazione.

## 2. Caricamento, cartella e integrità

Per almeno tre file (mono 48 kHz, stereo 48 kHz, 16 kHz):

- [ ] Caricare il WAV e verificare durata, sample rate, canali.
- [ ] Registrare hash e dimensione dell'originale.
- [ ] **Progetto → Apri cartella di WAV...**: il dialogo deve essere quello
      moderno di Windows, con barra del percorso modificabile, ricerca e
      cartelle sincronizzate. Provare un percorso con spazi e caratteri
      Unicode.
- [ ] Riaprire il dialogo: deve ricordare l'ultima cartella.
- [ ] Dopo apertura, analisi ed esportazione, verificare che hash e dimensione
      dell'originale non siano cambiati.
- [ ] Verificare che l'output sia in una cartella diversa dall'originale.

## 3. Analisi e falsi positivi

- [ ] Analizzare un take con respiri noti.
- [ ] Verificare che tutti gli eventi siano già inclusi: i contatori mostrano
      `Inclusi N/N`, non una coda di approvazioni.
- [ ] Ascoltare almeno 10 eventi; classificare: vero positivo, falso positivo,
      evento mancante.
- [ ] Escludere un falso positivo con `Canc` o **Escludi**: l'evento resta
      visibile e i contatori passano a `Inclusi N-1`, `Esclusi 1`.
- [ ] Reincludere con `A` o **Includi**.
- [ ] Aggiungere un respiro mancante con **Aggiungi regione sulla selezione**.
- [ ] Verificare che un evento escluso non entri nel piano.
- [ ] Salvare il report e annotare falsi positivi/mancati con timecode.

## 4. Mouse, pannello e scorciatoie

Aprire una sessione con due regioni ampie (almeno 0,5 s) o zoomare fino a
renderle larghe:

- [ ] Clic sul centro: l'evento si seleziona subito e il pannello mostra
      inizio, fine, durata, stato e modalità.
- [ ] Trascinare il centro: l'intera regione si sposta, la durata resta uguale.
- [ ] Trascinare il bordo sinistro: cambia solo l'inizio.
- [ ] Trascinare il bordo destro: cambia solo la fine.
- [ ] Il cursore cambia sui bordi e al centro.
- [ ] `Canc` esclude ma non elimina; `N`/`P`/`A`/`R`/`L`/`G` funzionano con il
      fuoco sulla forma d'onda e dopo aver cliccato un pulsante.
- [ ] La legenda in basso è sempre visibile; **F1** apre gli aiuti completi.
- [ ] **Modifica confini...** corregge inizio/fine numericamente.
- [ ] Pulsanti **Includi**, **Escludi**, **Attenua**, **Taglia**, **Dimezza**
      funzionano dal pannello.

## 4ter. Selezione, Undo/Redo e regioni manuali

- [ ] Clic su una regione: il bordo luminoso e le maniglie sono chiaramente
      visibili anche con molte regioni; lo stato INCLUSO/ESCLUSO è leggibile.
- [ ] `Ctrl+clic` su una seconda regione: la selezione multipla usa un colore
      diverso ed è distinguibile.
- [ ] Trascinare il centro: **un solo** `Ctrl+Z` riporta alla posizione e alla
      durata precedenti; `Ctrl+Y` ripristina.
- [ ] Trascinare un bordo: un solo Undo ripristina solo quel confine.
- [ ] Con 600 eventi il trascinamento resta fluido; il pannello non "salta".
- [ ] Aggiungere una regione manuale su un intervallo libero, escluderla e
      verificare che la nuova analisi la conservi; Undo annulla l'intera analisi
      in un passo.
- [ ] Eliminazione definitiva solo dal comando esplicito; `Canc` continua a
      escludere senza eliminare.

## 4quater. Segui cursore

- [ ] Con una vista zoomata, avviare la riproduzione con **Segui cursore**
      attivo: la vista avanza e la testina resta visibile.
- [ ] Disattivare il comando: la vista non viene più trascinata.
- [ ] Spostare la vista manualmente durante la riproduzione: l'inseguimento si
      disattiva invece di contrastare l'utente.
- [ ] **Vai alla posizione di riproduzione** riporta la vista sulla testina.

## 4quinquies. Impostazioni e anteprima

- [ ] Aprire `F2`: il dialogo mostra i profili rapido e i parametri avanzati.
- [ ] Modificare una soglia: l'anteprima locale Prima/Dopo aggiorna i conteggi
      mantenuti/aggiunti/rimossi **senza** analizzare l'intero file.
- [ ] **Annulla**: il progetto e le impostazioni confermate non cambiano.
- [ ] **OK** salva; chiudere e riaprire il programma: i valori sono ricaricati.
- [ ] **Applica** conferma senza chiudere; **Predefiniti** ripristina i valori.
- [ ] Salvare un preset e ricaricarlo; il file `.bcpreset` è leggibile.
- [ ] L'anteprima non aggiunge, sposta o elimina regioni del progetto.

## 4sexies. Apprendimento

- [ ] Su due registrazioni distinte, confermare esplicitamente almeno 6 respiri
      e segnare almeno 6 falsi positivi con i comandi del menu Apprendimento.
- [ ] **Impara dalle correzioni**: il profilo viene creato solo con esempi
      validati e split per file; senza dati sufficienti il programma rifiuta
      con un messaggio concreto.
- [ ] Attivare il profilo; una nuova analisi usa il calibratore. **Ripristina
      profilo generale** torna al modello base.
- [ ] Verificare nella guida che i pesi ONNX non vengono modificati e che
      un'inclusione/esclusione editoriale non diventa automaticamente una
      label di training.
- [ ] Riavviare: il profilo salvato viene ritrovato ma non attivato da solo.

## 4bis. MP3, FLAC e codec

- [ ] Aprire un MP3 reale: durata, sample rate, canali corretti; waveform e
      rilevamento funzionanti.
- [ ] Aprire una cartella mista WAV/MP3/FLAC: nessuna collisione di nome.
- [ ] Esportare con **Stesso formato**: MP3→MP3, WAV→WAV, FLAC→WAV.
- [ ] Scegliere esplicitamente MP3 CBR 128/192/256/320 e VBR Q0–Q9; verificare
      il bitrate nel file risultante.
- [ ] Verificare che la riesportazione MP3 sia dichiarata lossy e che il WAV
      resti disponibile.
- [ ] Controllare titolo/artista ID3 su MP3→MP3.
- [ ] Rinominare `libmp3lame.dll`: `bc_studio.exe` deve avviarsi e importare
      MP3; l'esportazione MP3 deve dare **un solo** messaggio, non errori a
      raffica; l'esportazione WAV deve funzionare.
- [ ] Estrarre lo ZIP in una cartella esterna e verificare che la DLL sia
      accanto all'EXE; non usare DLL trovate solo nel PATH di sviluppo.

## 5. Zoom

- [ ] Rotella + `Ctrl` e rotella da sola: zoom orizzontale centrato sul
      puntatore.
- [ ] Pulsanti `+`, `−`, **Adatta**: zoom e ritorno alla vista completa.
- [ ] `G` porta in vista il respiro selezionato.
- [ ] Zoom verticale `1×/2×/4×/8×`: cambia solo l'altezza del disegno, non il
      volume ascoltato.
- [ ] Dopo lo zoom la regione resta selezionata e si può ancora trascinare.

## 6. Attenua

- [ ] Applicare Attenua a un evento incluso.
- [ ] Verificare che la durata resti invariata.
- [ ] Misurare/valutare l'attenuazione attesa (−12 dB) e il fade.
- [ ] Esportare e riascoltare il punto: nessun click, pompo o buco.
- [ ] Ripetere su almeno due file diversi.

## 7. Taglia

- [ ] Applicare Taglia a un respiro incluso.
- [ ] Verificare la riduzione di durata attesa.
- [ ] Aprire il `.plan.json`/TimeMap e controllare la corrispondenza.
- [ ] Riascoltare il raccordo prima/dopo: assenza di click, thump, voce
      troncata o doppia consonante.
- [ ] Ripetere con margine 0 e con margine > 0.
- [ ] Provare un evento con nucleo molto piccolo: deve essere rifiutato o
      riportato, non tagliato in modo silenzioso.

## 8. Dimezza

- [ ] Applicare Dimezza al 50% a un evento incluso.
- [ ] Verificare che resti il 50% del **nucleo** tagliabile.
- [ ] Misurare la durata e confrontarla con la formula della guida.
- [ ] Riascoltare il raccordo: voce intelligibile, nessun artefatto.
- [ ] Ripetere con 25% e 75%.
- [ ] Verificare che i margini restino presenti.

## 9. Modalità globale, sessione e riapertura

- [ ] Applicare la modalità globale Attenua/Taglia/Dimezza e verificare che
      raggiunga tutti gli inclusi, lasciando intatte le eccezioni.
- [ ] Salvare una sessione con eventi inclusi, esclusi, manuali e modalità
      diverse.
- [ ] Chiudere l'applicazione.
- [ ] Riaprire la sessione: eventi, inclusioni e modalità devono coincidere.
- [ ] Esportare due volte e confrontare i piani (stessi timecode/decisioni).
- [ ] Provare a riaprire una sessione con WAV spostato: messaggio esplicito,
      nessun crash.

## 10. Riepilogo ed esportazione

- [ ] Prima di esportare compare **un solo** riepilogo globale con eventi
      rilevati, inclusi, esclusi, manuali, interventi che accorciano e durata
      tagliata stimata.
- [ ] Annullare la conferma: non deve essere scritto alcun file.
- [ ] Confermare: WAV, `.edit.json`, `.plan.json` e manifest nella cartella.
- [ ] Con un progetto di almeno 10 file, **Elabora ed esporta tutti**: nessuna
      conferma per evento, un solo riepilogo.
- [ ] Verificare che i file senza eventi inclusi siano saltati e riportati.
- [ ] Verificare gli hash degli originali dopo il batch.

## 11. Batch revisionato CLI (compatibilità)

- [ ] Preparare una cartella con 3–5 WAV e piani per almeno due.
- [ ] Eseguire `bc_studio_cli.exe batch-review ...`.
- [ ] Verificare `applied`/`skipped` e che i file senza piano restino
      `da_rivedere`.
- [ ] Esaminare `batch_review_report.json`.

## 12. Carico: centinaia di eventi

- [ ] Aprire una sessione con almeno 100 eventi automatici inclusi.
- [ ] Verificare che non venga chiesta alcuna approvazione individuale.
- [ ] Esportare e controllare che il piano contenga tutti gli eventi inclusi.

## 13. Gestione errori

Provare, su copie:

- [ ] file non WAV o estensione errata;
- [ ] WAV corrotto/troncato;
- [ ] cartella di output inesistente o non scrivibile;
- [ ] modello ONNX assente o non caricabile;
- [ ] evento fuori dai limiti o intervallo sovrapposto;
- [ ] annullamento di un'esportazione.

Per ogni caso: messaggio comprensibile, nessun crash, nessuna perdita
dell'originale. Annotare il comportamento atteso e quello osservato.

## 14. Ascolto dei raccordi

Per almeno 5 giunzioni Taglia e 5 Dimezza:

- [ ] Ascolto in cuffia e su monitor.
- [ ] Confronto A/B prima/dopo.
- [ ] Valutazione: 1 = inudibile, 2 = accettabile, 3 = udibile ma usabile,
      4 = artefatto evidente, 5 = inaccettabile.
- [ ] Annotare click, thump, respiro troncato, consonante persa, pompo.
- [ ] Ripetere su voce maschile/femminile se disponibile.

## 15. Uso quotidiano e progetto multi-file

- [ ] Trattare 3–5 take reali in sessioni separate.
- [ ] Misurare il tempo medio per take.
- [ ] Con almeno 10 WAV: **Analizza tutti**, correggere solo le eccezioni,
      **Elabora ed esporta tutti**.
- [ ] Mescolare Attenua, Taglia e Dimezza nello stesso progetto.
- [ ] Ascoltare l'anteprima di un file con Taglia/Dimezza.
- [ ] Salvare il progetto e riaprirlo: gli stati e le decisioni devono tornare.
- [ ] Provare **Riprendi autosalvataggio** dopo una chiusura forzata.

## 16. Criteri di uscita

La beta è promuovibile solo se:

- nessun originale è stato modificato (hash identici);
- nessun crash bloccante su file validi;
- non è richiesta alcuna approvazione individuale per gli eventi automatici;
- Attenua/Taglia/Dimezza rispettano la semantica dichiarata;
- la sessione si riapre con gli stessi dati;
- i raccordi sono accettabili alla maggioranza delle giunzioni;
- ogni errore ha un messaggio e un percorso di recupero.

Classificare ogni problema:

- **S1 bloccante** — crash, perdita dati, originale modificato;
- **S2 grave** — esportazione errata, sessione non riapribile, piano incoerente;
- **S3 minore** — messaggio poco chiaro, layout, lentezza;
- **S4 idea** — miglioramento non necessario per la release.

## 17. Checklist breve da consegnare

- [ ] ZIP verificato con SHA-256
- [ ] Avvio GUI e CLI
- [ ] 3 formati WAV caricati
- [ ] Dialogo cartelle moderno provato
- [ ] Hash originali invariati
- [ ] Eventi automatici già inclusi, eccezioni corrette con Canc/A
- [ ] Mouse: centro, bordi, cursori, selezione
- [ ] Scorciatoie con fuoco diverso
- [ ] Zoom orizzontale e verticale
- [ ] Pannello contestuale e legenda
- [ ] Attenua, Taglia, Dimezza
- [ ] Modalità globale
- [ ] Riepilogo unico prima dell'esportazione
- [ ] Sessione salvata e riaperta
- [ ] Progetto con almeno 10 WAV esportato
- [ ] Carico con centinaia di eventi
- [ ] Errori principali provati
- [ ] Raccordi ascoltati e valutati
- [ ] Note e report archiviati
