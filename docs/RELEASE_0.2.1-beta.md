# Release 0.2.1-beta — selezione, Undo reale, anteprima e apprendimento

Data: 2026-10-23. Build distinta dalla precedente 0.2.0-beta. Non è un
installer e non sostituisce il giudizio d'ascolto umano.

## Cosa cambia rispetto alla 0.2.0-beta

### 1. Selezione visibile

- Riempimento distinto per la regione selezionata, bordo luminoso di 3 px,
  cornice esterna, maniglie in alto e in basso.
- Etichetta `SEL`/`SELEZIONATO` e stato `INCLUSO`/`ESCLUSO` leggibili.
- La selezione multipla usa un colore diverso (viola) rispetto alla singola
  (blu); le regioni selezionate vengono disegnate sopra le altre.
- Regioni molto corte vengono allargate al minimo visivo senza cambiare i
  confini reali.

### 2. Undo/Redo reali

- Transazioni di cronologia: un trascinamento completo è **una sola**
  operazione annullabile, non centinaia di micro-passi.
- Funzionano menu e `Ctrl+Z`/`Ctrl+Y` per spostamento, confini, inclusione,
  esclusione, eliminazione, modalità e modifiche multi-evento.
- Undo/Redo aggiornano forma d'onda, pannello, contatori, selezione e anteprima;
  non riscrivono gli originali.

### 3. Regioni manuali complete

- Aggiunta su un intervallo libero, selezione, spostamento, ridimensionamento,
  esclusione, reinclusione, eliminazione e assegnazione Attenua/Taglia/Dimezza.
- Stessa logica e stessa cronologia delle regioni automatiche.
- La provenienza `automatic`/`manual` resta distinta; un'aggiunta manuale non
  certifica da sola un'etichetta di training.

### 4. Editing fluido e follow playhead

- Durante il trascinamento il pannello non viene ricostruito a ogni pixel: il
  ridisegno e i contatori si aggiornano in modo leggero, il pannello completo
  al rilascio.
- Cache dei picchi già esistente riusata; nuova diagnosi di performance:
  ridisegno completo con 600 eventi misurato dal test.
- **Segui cursore** ON/OFF, scorrimento durante la riproduzione, blocco su
  spostamento manuale e comando **Vai alla posizione di riproduzione**.

### 5. Impostazioni persistenti e preset

- Nuovo dialogo con **OK**, **Applica**, **Annulla**, **Predefiniti**,
  **Salva preset...**, **Carica preset...**.
- Profili rapido **Conservativo**, **Bilanciato**, **Alta sensibilità**: sono
  insiemi reali di parametri, non etichette commerciali.
- I parametri avanzati restano modificabili. I preset usano file `.bcpreset`.
- Le impostazioni confermate sono in
  `%APPDATA%\BreathClickStudio\detector_settings.ini` e vengono ricaricate al
  riavvio; **Annulla** non cambia i valori confermati.

### 6. Anteprima interattiva locale

- Analizza solo una finestra locale di 10–20 secondi intorno alla vista, non
  l'intero file; non richiede una nuova analisi complete per ogni modifica.
- Mostra waveform con proposte, confronto **Prima/Dopo** e conteggi
  mantenuti/aggiunti/rimossi.
- **Ascolta anteprima** riproduce la sola finestra locale; lo stesso pulsante
  ferma l'ascolto. Non modifica il progetto né l'audio originale.
- Cache locale (fino a 8 combinazioni file/finestra/parametri): tornando su
  una combinazione già vista l'analisi non viene ripetuta.
- Parametri e anteprima sono temporanei finché non si preme **OK/Applica**;
  il progetto non viene modificato dall'anteprima.
- L'analisi successiva usa una **riconciliazione**: conserva manuali,
  esclusioni e label verificate, rimuove solo automatici non più rilevati,
  aggiunge i nuovi e segnala le sovrapposizioni ambigue senza sovrascriverle.

### 7. Apprendimento dalle correzioni (prima versione reale)

- Etichette esplicite per regione: respiro confermato, falso positivo
  confermato, respiro mancato aggiunto e confermato, esclusione editoriale,
  non verificato.
- **Impara dalle correzioni** usa solo esempi confermati; richiede esempi
  positivi e negativi da almeno due registrazioni distinte e una validazione
  su file tenuti separati. Senza dati sufficienti o senza superare la
  validazione il profilo non viene creato.
- Il profilo personale è un calibratore su score del rilevatore + feature DSP,
  salvato in `%APPDATA%\BreathClickStudio\personal_profile.ini`, attivabile e
  reversibile.
- **I pesi ONNX di Respiro-en non vengono modificati automaticamente.** Non si
  chiama "training" la semplice regolazione di una soglia. Il fine-tuning
  PyTorch completo resta un lavoro futuro separato; l'uso normale non richiede
  Python.

## Verifiche eseguite

- Build Release con Visual Studio 2022 + CMake 3.28.6.
- **26/26 test CTest** superati dopo le modifiche (build finale).
- GUI reale: clic, bordi, `Canc`/`R`/`A`, pulsanti, modalità, zoom,
  trascinamento con Undo/Redo, regione manuale, esclusione/reinclusione,
  eliminazione, rendering pixel della selezione, nuova analisi con
  conservazione della regione manuale esclusa e Undo in un passo,
  dialogo cartelle moderno.
- `bc_studio_detection_settings`: apertura dialogo, anteprima Prima/Dopo,
  aggiornamento dei conteggi al cambio soglia, OK e salvataggio, riavvio con
  ricarica, Annulla senza modifiche, progetto invariato.
- `bc_studio_performance`: ridisegno completo con 600 eventi misurato; soglia
  di test prudente.
- `bc_learning_tests`: riconciliazione, Undo, etichette, training rifiutato
  senza dati sufficienti, profilo valido, salvataggio/ricarica e rollback.
- Test esistenti su WAV/MP3/FLAC, 600 eventi, workflow, progetto, codec.
- Verifica del pacchetto estratto e delle dipendenze PE con
  `scripts/verify_release.ps1`.

## Limiti residui

- La prova su una macchina Windows pulita senza Visual Studio non è stata
  eseguita.
- Il giudizio d'ascolto dei raccordi Taglia/Dimezza resta manuale.
- L'anteprima è locale e sincrona: non è presentata come un job in background
  con cancellazione; evita comunque l'analisi dell'intero file.
- Il profilo personale non è un addestramento della rete; è un calibratore
  locale e richiede dati validati.
- Dispositivo audio: predefinito di Windows. ASIO/Apollo/REAPER non toccati.
- Release candidata, non installer certificato.
