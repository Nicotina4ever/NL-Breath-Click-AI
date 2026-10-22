# Guida operativa — BreathClick Studio 0.2.0-beta

Questa guida descrive la versione consegnata. Non copre REAPER, training o
strumenti di sviluppo. Il WAV originale non viene mai modificato.

## 1. Avvio e progetto

1. Estrarre lo ZIP in una cartella scrivibile.
2. Avviare `bc_studio.exe`.
3. Menu **Progetto → Apri cartella di WAV...**: si apre il dialogo moderno di
   Windows, con barra del percorso modificabile, ricerca, dischi e cartelle
   sincronizzate. Sono accettati anche file indicati sulla riga di comando.
4. Il pannello a sinistra mostra i file, lo stato e il numero di eventi.

Stati visibili:

- `da analizzare`: file importato;
- `analizzato`: eventi rilevati e **già inclusi** nel piano, salvo eccezioni;
- `elaborato`: file già esportato;
- `errore`: ultima operazione fallita; il messaggio è nel report.

Doppio clic su una riga, oppure **Ctrl+PagSu / Ctrl+PagGiù**, cambia file.
`Ctrl+Shift+O` apre una nuova cartella; `Ctrl+Shift+S` salva il progetto.

## 2. Analizzare tutti

**Progetto → Analizza tutti i file** analizza ogni WAV in sequenza. Il titolo
mostra l'avanzamento. Tutti gli eventi rilevati sono inclusi automaticamente:
non serve approvarli uno per uno. Le proposte automatiche **non sono**
etichette di training (`training_eligible = false`).

## 3. Correggere le eccezioni

La forma d'onda risponde al mouse:

- **clic** su una regione: la seleziona e aggiorna il pannello contestuale;
- **trascina il centro** della regione: sposta l'intero evento mantenendo la
  durata;
- **trascina un bordo**: modifica solo inizio o fine; il cursore cambia;
- **Ctrl+clic**: selezione multipla;
- **Canc**: esclude l'evento dal piano ma non lo cancella dal progetto;
- **A** / **R**: reincludi / escludi l'evento o il gruppo;
- **Elimina definitivamente** esiste solo come comando esplicito nel menu
  Regioni.

Scorciatoie attive anche con il fuoco sulla forma d'onda:

| Tasto | Azione |
|---|---|
| `N` / `P` | evento successivo / precedente |
| `A` / `R` | includi / escludi |
| `L` | ascolta il contesto |
| `Canc` | esclude (non elimina) |
| `G` | vai al respiro selezionato |
| `Spazio` | riproduci / pausa |
| `Ctrl+Z` / `Ctrl+Y` | annulla / ripristina |
| `+` / `-` | zoom orizzontale |
| `Ctrl+rotella` o rotella | zoom centrato sul puntatore |
| `F1` | elenco completo dei tasti |

Il pannello contestuale mostra subito `Respiro selezionato`, stato
Incluso/Escluso, inizio e fine in secondi, durata in millisecondi, intervento,
fade e margine. **Modifica confini...** apre un dialogo numerico per correggere
inizio e fine senza trascinare.

## 4. Pannello contestuale e legenda

Il pannello a destra contiene:

- contatori `Rilevati`, `Inclusi`, `Esclusi`, `Manuali`;
- pulsanti **Includi**, **Escludi**, **Modifica confini...**;
- modalità **Attenua**, **Taglia**, **Dimezza** per l'evento;
- ampiezza verticale `1×/2×/4×/8×`, pulsanti `Zoom −`, `Adatta`, `Zoom +`.

La legenda in basso è sempre visibile. I tooltip spiegano i comandi principali;
**F1** apre la finestra completa degli aiuti.

## 5. Modalità e parametri

- **Attenua**: abbassa di −12 dB con fade; la durata non cambia.
- **Taglia**: rimuove il nucleo e ricompatta la timeline.
- **Dimezza**: conserva una percentuale del nucleo tagliabile (25/50/75% o
  valore scelto). La percentuale si riferisce al nucleo, non all'intero
  respiro.

La **modalità globale** del menu Regioni si applica a tutti gli eventi inclusi;
le eccezioni restano. Una modalità assegnata a un evento escluso viene
conservata e verrà applicata se l'evento torna incluso.

Menu **Rilevamento → Attenuazione e fade...** imposta attenuazione, fade e
**crossfade Taglia/Dimezza**. Il crossfade è un overlap-add: la durata cala dei
campioni di sovrapposizione e il report espone `crossfade_frames` e
`removed_samples`. Impostare 0 per il vecchio raccordo a rampa.

## 6. Zoom orizzontale e verticale

- Rotella + `Ctrl` (o rotella) per lo zoom orizzontale centrato sul puntatore;
  pulsanti `+` / `−` e **Adatta** per lo zoom ancorato alla regione selezionata.
- Zoom verticale indipendente `1×/2×/4×/8×`: cambia solo il disegno, non il
  guadagno audio. Il valore `1×` è il ripristino.
- **Vai al respiro selezionato** (`G`) porta la regione in vista.

## 7. Anteprima, riepilogo ed esportazione

- **Anteprima del risultato** calcola il WAV di prova senza scrivere file.
- Prima di esportare compare un unico riepilogo globale: file, eventi rilevati,
  inclusi, esclusi, aggiunti manualmente, interventi che accorciano e durata
  tagliata stimata. Una sola conferma; nessuna conferma per evento.
- **Progetto → Elabora ed esporta tutti i file...** elabora tutti gli eventi
  inclusi. Ogni uscita è scritta su un file temporaneo e sostituita in modo
  atomico; l'originale non viene mai sovrascritto.
- Ogni file riceve `*_breathclick.wav`, `.edit.json` e `.plan.json`; nella
  cartella compare `breathclick_export_report.json`.

I file senza eventi inclusi vengono saltati e riportati nel manifest.

## 8. Salvataggio, riapertura e recupero

- **Progetto → Salva progetto** salva un `.bcnproj.json`. Accanto compare
  `.breathclick_sessions/` con una sessione per file (regioni, inclusioni,
  modalità, correzioni).
- **Progetto → Apri progetto** riapre file e decisioni.
- L'autosalvataggio viene scritto periodicamente in
  `%TEMP%\BreathClick\recovery.bcnproj.json`. **Progetto → Riprendi
  autosalvataggio** lo riapre dopo un crash.

Il progetto contiene percorsi; se i WAV vengono spostati insieme al file di
progetto, i percorsi relativi restano validi.

## 9. Formati, originali e audio

WAV PCM 16/24/32 bit, float 32, mono/stereo e WAVE_FORMAT_EXTENSIBLE. Sample
rate e canali vengono mantenuti; i chunk RIFF/BWF compatibili vengono
preservati e quelli non più validi vengono rimossi con nota nel report.
Verificare sempre l'hash dell'originale prima e dopo il lavoro.

L'ascolto usa il dispositivo audio predefinito di Windows. ASIO, Apollo e
REAPER non vengono aperti né modificati.

## 10. Errori e limiti reali

- Il pacchetto non è un installer: è uno ZIP da estrarre.
- La fusione AI/DSP resta sperimentale.
- Il crossfade è un overlap-add lineare/coseno tra i bordi; va giudicato in
  ascolto.
- Un evento fuori dai limiti o una sovrapposizione di interventi di timeline
  viene rifiutato e riportato; non viene scritto un risultato parziale.
- Non sono dichiarate prove su una macchina Windows pulita senza Visual
  Studio: il collaudo finale va fatto dall'utente.
- La selezione esplicita del dispositivo di uscita non è ancora esposta.
- Non c'è integrazione REAPER attiva in questa release.

## 11. Buone pratiche

- Lavorare su copie; conservare gli originali in sola lettura.
- Ascoltare i raccordi Taglia/Dimezza in cuffia e su monitor.
- Salvare il progetto prima di un batch lungo.
- Controllare `breathclick_export_report.json` e i `.edit.json`.
- Annotare gli errori con numero di file, tasto, stato e messaggio.
