# Guida operativa — BreathClick Studio 0.1.0-beta

Questa guida descrive soltanto la versione consegnata nella release candidata.
Non copre REAPER, training o strumenti di sviluppo.

## 1. Aprire un file

1. Avviare `bc_studio.exe`.
2. Menu **File → Apri** e scegliere un WAV.
3. La forma d'onda mostra il file caricato; la barra di stato riporta durata,
   sample rate, canali e numero di eventi.

L'audio originale non viene mai modificato. L'ascolto avviene su una copia di
lavoro; l'esportazione crea un nuovo file.

## 2. Analizzare

Menu **Rilevamento → Analizza** (o il comando equivalente nella GUI).

Dopo l'analisi gli eventi sono **proposti**, non approvati:

- `approvati: 0/N` nella barra di stato;
- nessun evento entra nel piano finché non viene approvato;
- Taglia e Dimezza sono bloccate sugli eventi non approvati.

Il rilevatore può essere DSP, Respiro-en ONNX o fusione, secondo la build
consegnata e il modello presente in `models\generale\`.

## 3. Revisione dei falsi positivi

Per ogni evento:

- **Evento successivo / precedente** per spostarsi;
- **Ascolta l'evento** per ascoltare il contesto;
- **Conferma** per approvare un intervento reale;
- **Rifiuta** per escluderlo dal piano;
- **Aggiungi** per inserire un evento non rilevato.

Dopo la revisione controllare il conteggio `approvati: N/N` e riascoltare i
punti dubbi. Un rifiuto è una decisione editoriale, non una verità assoluta.

## 4. Scegliere la modalità

- **Attenua**: abbassa l'evento di −12 dB (configurabile) con fade di 15 ms
  (configurabile); la durata resta invariata.
- **Taglia**: rimuove il nucleo dell'intervallo approvato e raccorda i bordi
  con una rampa di fade; la timeline si accorcia.
- **Dimezza**: conserva una percentuale configurabile del nucleo tagliabile e
  rimuove la parte centrale; la percentuale si riferisce al nucleo, non
  all'intero respiro.

I margini configurati restano sempre. La modalità può essere applicata al
singolo evento o agli eventi selezionati.

## 5. Anteprima e applicazione

1. **Anteprima** calcola il piano senza scrivere il file.
2. Controllare durata risultante, eventi e TimeMap.
3. **Applica** modifica la copia di lavoro.
4. **Esporta** produce:
   - WAV elaborato;
   - `.edit.json` con il report;
   - `.plan.json` con piano e TimeMap.

Il file originale resta intatto. In caso di errore, l'esportazione non deve
sovrascrivere l'originale.

## 6. Salvare e riaprire la sessione

Menu **File → Salva sessione** salva un file `.bcnstudio.json`.

Per riprendere:

1. **File → Apri sessione**;
2. scegliere il file `.bcnstudio.json`;
3. verificare che gli eventi approvati/rifiutati e le modalità siano
   ripristinati.

Conservare sessione e WAV nella stessa cartella o in cartelle collegate, così
i percorsi restano riconoscibili.

## 7. Batch revisionato

Il batch revisionato applica solo i file per cui esiste un piano:

```powershell
.\bc_studio_cli.exe batch-review .\input --out-dir .\output --plans .\piani
```

I file senza piano restano `da_rivedere`; l'originale non viene toccato.
Controllare il report `batch_review_report.json` per applicati e saltati.

## 8. Errori e limiti

- File non WAV, WAV corrotto, formato non supportato o cartella di output non
  scrivibile devono produrre un messaggio esplicito, non un crash.
- Eventi sovrapposti o fuori dai limiti vengono rifiutati/scartati e
  riportati.
- Se il modello ONNX manca o non è caricabile, usare il rilevatore DSP e
  segnalare il problema nel collaudo.
- Il raccordo di Taglia/Dimezza è una rampa fade, non un overlap-add: va
  giudicato in ascolto.
- Non è presente un installer: la release è uno ZIP da estrarre.

## 9. Formati

WAV PCM 16/24/32 bit, float 32, mono/stereo e WAVE_FORMAT_EXTENSIBLE. Il
sample rate viene mantenuto. Il file di output conserva i metadati RIFF/BWF
compatibili; i chunk non più validi vengono rimossi e riportati.

## 10. Buone pratiche

- Lavorare sempre su copie.
- Verificare l'hash dell'originale prima e dopo il collaudo.
- Ascoltare i raccordi in cuffia e su monitor.
- Salvare la sessione prima di ogni esportazione.
- Non usare questa beta come unico archivio di un lavoro professionale.
