# Protocollo beta — BreathClick Studio 0.2.0-beta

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
- [ ] Verificare lo SHA-256 con `SHA256SUMS.txt`.
- [ ] Avviare `bc_studio.exe`: finestra visibile, nessun errore.
- [ ] Eseguire `bc_studio_cli.exe selftest`: esito OK.
- [ ] Verificare che `bc_studio_cli.exe --help` non richieda Python o REAPER.
- [ ] Chiudere e riavviare: nessun file residuo obbligatorio nella cartella
      dell'applicazione (esclusi log/sessioni scelti dall'utente).

## 2. Caricamento e integrità

Per almeno tre file (mono 48 kHz, stereo 48 kHz, 16 kHz):

- [ ] Caricare il WAV e verificare durata, sample rate, canali.
- [ ] Registrare hash e dimensione dell'originale.
- [ ] Dopo apertura, analisi ed esportazione, verificare che hash e dimensione
      dell'originale non siano cambiati.
- [ ] Verificare che l'output sia in una cartella diversa dall'originale.

## 3. Analisi e falsi positivi

- [ ] Analizzare un take con respiri noti.
- [ ] Verificare `approvati: 0/N` dopo l'analisi.
- [ ] Ascoltare almeno 10 eventi; classificare: vero positivo, falso positivo,
      evento mancante.
- [ ] Confermare, rifiutare e aggiungere eventi; verificare il conteggio.
- [ ] Verificare che un evento rifiutato non entri nel piano.
- [ ] Salvare il report e annotare falsi positivi/mancati con timecode.

## 4. Attenua

- [ ] Applicare Attenua a un evento confermato.
- [ ] Verificare che la durata resti invariata.
- [ ] Misurare/valutare l'attenuazione attesa (−12 dB) e il fade.
- [ ] Esportare e riascoltare il punto: nessun click, pompo o buco.
- [ ] Ripetere su almeno due file diversi.

## 5. Taglia

- [ ] Applicare Taglia a un respiro confermato.
- [ ] Verificare la riduzione di durata attesa.
- [ ] Aprire il `.plan.json`/TimeMap e controllare la corrispondenza.
- [ ] Riascoltare il raccordo prima/dopo: assenza di click, thump, voce
      troncata o doppia consonante.
- [ ] Ripetere con margine 0 e con margine > 0.
- [ ] Provare un evento con nucleo molto piccolo: deve essere rifiutato o
      riportato, non tagliato in modo silenzioso.

## 6. Dimezza

- [ ] Applicare Dimezza al 50% a un evento confermato.
- [ ] Verificare che resti il 50% del **nucleo** tagliabile.
- [ ] Misurare la durata e confrontarla con la formula della guida.
- [ ] Riascoltare il raccordo: voce intelligibile, nessun artefatto.
- [ ] Ripetere con 25% e 75%.
- [ ] Verificare che i margini restino presenti.

## 7. Revisione, sessione e riapertura

- [ ] Salvare una sessione con eventi approvati, rifiutati e modalità diverse.
- [ ] Chiudere l'applicazione.
- [ ] Riaprire la sessione: eventi, approvazioni e modalità devono coincidere.
- [ ] Esportare due volte e confrontare i piani (stessi timecode/decisioni).
- [ ] Provare a riaprire una sessione con WAV spostato: messaggio esplicito,
      nessun crash.

## 8. Batch revisionato

- [ ] Preparare una cartella con 3–5 WAV e piani per almeno due.
- [ ] Eseguire `bc_studio_cli.exe batch-review ...`.
- [ ] Verificare `applied`/`skipped` e che i file senza piano restino
      `da_rivedere`.
- [ ] Verificare gli hash degli originali dopo il batch.
- [ ] Esaminare `batch_review_report.json`.

## 9. Gestione errori

Provare, su copie:

- [ ] file non WAV o estensione errata;
- [ ] WAV corrotto/troncato;
- [ ] cartella di output inesistente o non scrivibile;
- [ ] modello ONNX assente o non caricabile;
- [ ] evento fuori dai limiti o intervallo sovrapposto;
- [ ] annullamento di un'esportazione.

Per ogni caso: messaggio comprensibile, nessun crash, nessuna perdita
dell'originale. Annotare il comportamento atteso e quello osservato.

## 10. Ascolto dei raccordi

Per almeno 5 giunzioni Taglia e 5 Dimezza:

- [ ] Ascolto in cuffia e su monitor.
- [ ] Confronto A/B prima/dopo.
- [ ] Valutazione: 1 = inudibile, 2 = accettabile, 3 = udibile ma usabile,
      4 = artefatto evidente, 5 = inaccettabile.
- [ ] Annotare click, thump, respiro troncato, consonante persa, pompo.
- [ ] Ripetere su voce maschile/femminile se disponibile.

## 11. Uso quotidiano

- [ ] Trattare 3–5 take reali in sessioni separate.
- [ ] Misurare il tempo medio per take.
- [ ] Annotare i passaggi che richiedono più tempo o sono ambigui.
- [ ] Salvare sessione, WAV, report e note per ogni take.

## 12. Progetto multi-file (novità 0.2.0)

- [ ] Aprire una cartella con almeno 10 WAV da **Progetto → Apri cartella**.
- [ ] Controllare che il pannello elenchi tutti i file e lo stato iniziale.
- [ ] **Progetto → Analizza tutti i file** e attendere la fine.
- [ ] Verificare gli stati `da revisionare` e i conteggi eventi.
- [ ] Revisionare con `N`, `P`, `L`, `A`, `R` almeno 3 file.
- [ ] Usare **Approva tutti gli eventi di tutti i file** su un gruppo di prova
      e verificare che il conteggio passi ad approvato.
- [ ] Mescolare Attenua, Taglia e Dimezza nello stesso progetto.
- [ ] Ascoltare l'anteprima di un file con Taglia/Dimezza.
- [ ] Salvare il progetto e riaprirlo: gli stati e le decisioni devono tornare.
- [ ] Esportare tutti in una cartella nuova e controllare che ogni file abbia
      WAV, `.edit.json`, `.plan.json` e che il manifest riporti `elaborato`.
- [ ] Verificare che gli originali non siano cambiati.
- [ ] Provare **Riprendi autosalvataggio** dopo una chiusura forzata.

## 13. Criteri di uscita

La beta è promuovibile solo se:

- nessun originale è stato modificato (hash identici);
- nessun crash bloccante su file validi;
- Attenua/Taglia/Dimezza rispettano la semantica dichiarata;
- la sessione si riapre con gli stessi dati;
- i raccordi sono accettabili alla maggioranza delle giunzioni;
- ogni errore ha un messaggio e un percorso di recupero.

Classificare ogni problema:

- **S1 bloccante** — crash, perdita dati, originale modificato;
- **S2 grave** — esportazione errata, sessione non riapribile, piano incoerente;
- **S3 minore** — messaggio poco chiaro, layout, lentezza;
- **S4 idea** — miglioramento non necessario per la release.

## 14. Checklist breve da consegnare

- [ ] ZIP verificato con SHA-256
- [ ] Avvio GUI e CLI
- [ ] 3 formati WAV caricati
- [ ] Hash originali invariati
- [ ] Revisione falsi positivi completata
- [ ] Attenua provato
- [ ] Taglia provato
- [ ] Dimezza provato
- [ ] Sessione salvata e riaperta
- [ ] Batch revisionato provato
- [ ] Errori principali provati
- [ ] Raccordi ascoltati e valutati
- [ ] Note e report archiviati
