# Guida operativa — BreathClick Studio 0.2.0-beta

Questa guida descrive soltanto la versione consegnata. Non copre REAPER,
training o strumenti di sviluppo. Il WAV originale non viene mai modificato.

## 1. Avvio e progetto

1. Estrarre lo ZIP in una cartella scrivibile.
2. Avviare `bc_studio.exe`.
3. Menu **Progetto → Apri cartella di WAV...** e scegliere la cartella con gli
   spot (sono accettati anche i file indicati sulla riga di comando).
4. Il pannello a sinistra mostra i file, lo stato e il numero di eventi.

Gli stati sono:

- `da analizzare`: file importato;
- `da revisionare`: analisi fatta, eventi proposti da approvare/rifiutare;
- `approvato`: tutti gli eventi residui sono approvati;
- `elaborato`: il file è già stato esportato;
- `errore`: l'ultima operazione è fallita; il messaggio è nel report.

Doppio clic su una riga, oppure **Ctrl+PagSu / Ctrl+PagGiù**, cambia file.
`Ctrl+Shift+O` apre una nuova cartella; `Ctrl+Shift+S` salva il progetto.

## 2. Analizzare tutti

**Progetto → Analizza tutti i file** analizza ogni WAV in sequenza. Il titolo
mostra l'avanzamento. Gli eventi restano proposti finché non vengono
approvati: l'IA non decide al posto dell'utente.

## 3. Revisione veloce

Scorciatoie attive anche quando il fuoco è sulla forma d'onda:

| Tasto | Azione |
|---|---|
| `Spazio` | riproduci / pausa |
| `N` / `P` | evento successivo / precedente |
| `L` | ascolta il contesto dell'evento |
| `A` | approva l'evento o gli eventi selezionati |
| `R` | rifiuta l'evento o gli eventi selezionati |
| `Ctrl+A` | seleziona tutto l'audio (non gli eventi) |
| `F1` | elenco completo dei tasti |

Nel menu **Regioni**:

- **Seleziona tutti gli eventi** e poi **Approva tutti i proposti** per un
  gruppo;
- **Approva tutti gli eventi di tutti i file** dal menu **Progetto** per una
  cartella di spot;
- **Aggiungi regione sulla selezione** per inserire un respiro mancante;
- **Elimina regione** per un falso positivo;
- trascinare i bordi della regione con il mouse per correggere la finestra;
- `Ctrl+Z` / `Ctrl+Y` annullano e ripristinano le correzioni.

`approvato` è una decisione editoriale. Non è una classificazione e non rende
l'evento automaticamente utilizzabile per il training.

## 4. Modalità e parametri

Per evento o per gli eventi selezionati:

- **Attenua**: abbassa di −12 dB con fade; la durata non cambia.
- **Taglia**: rimuove il nucleo e ricompatta la timeline.
- **Dimezza**: conserva una percentuale del nucleo tagliabile (25/50/75% o
  valore scelto). La percentuale si riferisce al nucleo, non all'intero
  respiro.

Menu **Rilevamento → Attenuazione e fade...** imposta attenuazione, fade e
**crossfade Taglia/Dimezza** in millisecondi. Il crossfade è un overlap-add:
la durata cala dei campioni di sovrapposizione e il report espone sia
`crossfade_frames` sia `removed_samples`. Impostare 0 per il vecchio raccordo
a rampa.

## 5. Anteprima, esportazione e batch

- **Anteprima del risultato** calcola il WAV di prova senza scrivere file.
- **Applica ed esporta il risultato...** salva il file scelto e i report.
- **Progetto → Elabora ed esporta tutti i file...** sceglie una cartella e
  elabora i file approvati. Ogni uscita è scritta prima su un file temporaneo
  e poi sostituita in modo atomico; non viene mai scritta sopra l'originale.
- Ogni file riceve `*_breathclick.wav`, `.edit.json` e `.plan.json`; nella
  cartella compare `breathclick_export_report.json` con stato, uscita ed
  errore di ogni file. Un errore non interrompe gli altri file.

I file senza eventi approvati vengono saltati e restano tracciati, non
bloccano il batch.

## 6. Salvataggio, riapertura e recupero

- **Progetto → Salva progetto** salva un `.bcnproj.json`. Accanto compare
  `.breathclick_sessions/` con una sessione per file (regioni, approvazioni,
  modalità, correzioni).
- **Progetto → Apri progetto** riapre file e decisioni.
- L'autosalvataggio viene scritto periodicamente in
  `%TEMP%\BreathClick\recovery.bcnproj.json` e alla chiusura. **Progetto →
  Riprendi autosalvataggio** lo riapre dopo un crash.

Il progetto contiene percorsi; se i WAV vengono spostati insieme al file di
progetto, i percorsi relativi restano validi. Non spostare o rinominare i
sorgenti durante un lavoro aperto.

## 7. Formati e originali

WAV PCM 16/24/32 bit, float 32, mono/stereo e WAVE_FORMAT_EXTENSIBLE. Sample
rate e canali vengono mantenuti; i chunk RIFF/BWF compatibili vengono
preservati e quelli non più validi vengono rimossi con nota nel report.
Verificare sempre l'hash dell'originale prima e dopo il lavoro.

## 8. Errori e limiti reali

- Il pacchetto non è un installer: è uno ZIP da estrarre.
- La fusione AI/DSP resta sperimentale e non viene ottimizzata su misura.
- Il crossfade è una sovrapposizione lineare/coseno tra i bordi; non è un
  modello di restauro acustico e va giudicato in ascolto.
- Un evento fuori dai limiti o una sovrapposizione di interventi di timeline
  viene rifiutato e riportato; non viene scritto un risultato parziale.
- Non sono dichiarate prove su una macchina Windows pulita senza Visual
  Studio: il collaudo va fatto dall'utente.
- Non c'è ancora integrazione REAPER attiva. Il motore produce marker/regioni
  e TimeMap documentati per il futuro adattatore, senza avviare la DAW.

## 9. Buone pratiche

- Lavorare su copie; conservare gli originali in sola lettura.
- Ascoltare i raccordi Taglia/Dimezza in cuffia e su monitor.
- Salvare il progetto prima di un batch lungo.
- Controllare `breathclick_export_report.json` e i `.edit.json`.
- Annotare gli errori con numero di file, tasto, stato e messaggio.
