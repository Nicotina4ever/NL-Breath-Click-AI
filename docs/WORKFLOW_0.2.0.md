# BreathClick Studio 0.2.0-beta — flusso di lavoro

Questa è la revisione del flusso **Rileva → correggi le eccezioni → elabora**.
L'utente non deve confermare uno per uno gli eventi proposti dal rilevatore.

## 1. Progetto e sessioni

Il progetto è un `.bcnproj.json` (schema 1) con:

- elenco ordinato dei file, stato e conteggi;
- percorso della sessione interna in `.breathclick_sessions/`;
- impostazioni di editing (riduzione, fade, crossfade, detector);
- output già prodotti, se presenti.

Le sessioni `.bcnstudio.json` conservano regioni, stato di inclusione,
modalità, correzioni, fade e guadagno. Un evento automatico viene salvato come
`state = proposed`, `training_eligible = false`: è una **proposta già inclusa
nel piano**, non un'etichetta umana verificata. Il flag interno `approved`
resta per compatibilità del motore.

L'autosalvataggio usa `%TEMP%\BreathClick\recovery.bcnproj.json`; si riprende
dal menu **Progetto → Riprendi autosalvataggio**.

## 2. Stati visibili

| Stato interno | Significato |
|---|---|
| `da_analizzare` | importato, nessuna analisi |
| `analizzato` | analisi fatta; tutti gli eventi sono inclusi salvo eccezioni |
| `elaborato` | esportato con successo |
| `errore` | ultimo errore registrato |

Il pannello contestuale mostra sempre quattro numeri:
`Rilevati`, `Inclusi`, `Esclusi`, `Manuali`. Non esiste uno stato
`da_revisionare` obbligatorio.

## 3. Interazione sulla forma d'onda

- **Clic** su una regione: la seleziona subito e il pannello mostra inizio,
  fine, durata, stato e modalità.
- **Trascinamento del centro**: sposta l'intera regione mantenendo la durata.
- **Trascinamento di un bordo**: modifica solo quel confine; il cursore cambia
  (`↔` sui bordi, `✥` al centro). I confini sono limitati al file e la durata
  non può diventare negativa.
- **Regioni corte**: a zoom “adatta” una regione di pochi pixel non viene
  trattata come due bordi; si afferra il centro. I bordi diventano attivi dopo
  lo zoom orizzontale.
- **Ctrl+clic** aggiunge o toglie una regione dalla selezione multipla.
- **Canc** esclude l'evento selezionato dal piano; non lo cancella dal
  documento. Si può reincludere con `A` o con il pulsante **Includi**.
  **Elimina definitivamente** è un comando separato nel menu Regioni.

Scorciatoie, tutte attive anche con il fuoco sulla forma d'onda:

| Tasto | Azione |
|---|---|
| `N` / `P` | evento successivo / precedente |
| `A` / `R` | includi / escludi l'evento o il gruppo selezionato |
| `L` | ascolta il contesto dell'evento |
| `Canc` | esclude (non elimina) l'evento selezionato |
| `G` | vai al respiro selezionato |
| `Spazio` | riproduci / pausa |
| `Ctrl+Z` / `Ctrl+Y` | annulla / ripristina |
| `+` / `-` | zoom orizzontale |
| `Ctrl+rotella` o rotella | zoom orizzontale centrato sul puntatore |
| `F1` | elenco completo degli aiuti |

## 4. Pannello contestuale

Mostra, per l'evento selezionato:

- `Respiro selezionato` / `Click selezionato`;
- `Incluso`, `Escluso (resta nel progetto)` o `Incluso automaticamente`;
- inizio e fine in secondi, durata in millisecondi;
- intervento (`Attenua −12 dB`, `Taglia`, `Dimezza 50%`) e fade/margine;
- pulsanti **Includi**, **Escludi**, **Modifica confini...**;
- modalità per singolo evento;
- ampiezza verticale `1×/2×/4×/8×`, pulsanti `Zoom −`, `Adatta`, `Zoom +`.

La legenda è sempre visibile in basso. I tooltip descrivono i comandi
principali e **F1** apre l'elenco completo.

## 5. Modalità e correzioni

Per singolo evento o per un gruppo selezionato:

- **Attenua**: abbassa di −12 dB con fade; la durata non cambia.
- **Taglia**: rimuove il nucleo e ricompatta la timeline.
- **Dimezza**: conserva una percentuale del nucleo tagliabile (25/50/75% o
  valore scelto).

La **modalità globale** del menu Regioni si applica a tutti gli eventi inclusi;
le eccezioni per singolo evento o gruppo restano. La modalità assegnata a un
evento escluso viene conservata e verrà applicata se l'evento torna incluso.

`Ctrl+Z` annulla le correzioni. Il documento originale non viene mai
modificato: l'elaborazione produce file separati.

## 6. Zoom

- Zoom orizzontale con rotella + `Ctrl` (o rotella), pulsanti `+`/`−` e
  **Adatta**. Il pulsante `+`/`−` ancora al centro della regione selezionata;
  la rotella ancora al puntatore.
- Zoom verticale indipendente `1×/2×/4×/8×`; agisce solo sul disegno, non sul
  guadagno audio. Il valore `1×` è il ripristino.

## 7. Anteprima, riepilogo ed esportazione

- **Anteprima del risultato** calcola il WAV di prova senza scrivere file e
  senza conferme evento per evento.
- Prima di **Applica ed esporta** / **Elabora ed esporta tutti i file** viene
  mostrato un riepilogo con: file, eventi rilevati, inclusi, esclusi, aggiunti
  manualmente, interventi che accorciano e durata tagliata stimata.
  Una sola conferma globale; nessuna conferma per evento.
- Ogni file produce `*_breathclick.wav`, `.edit.json` e `.plan.json`; la
  cartella riceve `breathclick_export_report.json`.
- I file senza eventi inclusi vengono saltati e riportati nel manifest.

## 8. Selezione della cartella

**Progetto → Apri cartella di WAV...** usa il dialogo moderno di Windows
(`IFileOpenDialog` + `FOS_PICKFOLDERS` + `FOS_FORCEFILESYSTEM`): barra del
percorso modificabile, ricerca, dischi e cartelle sincronizzate, nomi Unicode
con spazi. L'ultima cartella scelta viene ricordata.

## 9. Test automatici rilevanti

- `bc_studio_gui_interaction`: sessione con due respiri ampi; clic, selezione,
  trascinamento centro, bordo sinistro, bordo destro, `Canc`, `R`/`A`, pulsanti
  contestuali, modalità singola e globale, anteprima, zoom, dialogo cartelle
  moderno, originali invariati.
- `bc_studio_bulk_events`: 600 eventi automatici inclusi esportati senza
  approvazioni individuali.
- `bc_studio_workflow`: 3 WAV analizzati ed esportati senza approvazioni.
- `bc_studio_project_gui`, `bc_studio_project` (headless), crossfade e formati.
- Suite completa: `ctest --test-dir build -C Release --output-on-failure`.

## 10. Limiti reali

- Il collaudo automatico usa anche segnali sintetici; il giudizio finale è in
  ascolto sul materiale reale.
- La fusione AI/DSP resta sperimentale.
- Il crossfade è un overlap-add tra i bordi, non un modello di restauro.
- La selezione del dispositivo audio di uscita non è ancora esposta: si usa il
  dispositivo predefinito di Windows. ASIO, Apollo e REAPER non vengono toccati.
- Nessun training è stato avviato.
- `.bcnproj.json` è schema 1 senza migrazione automatica.


## Aggiornamento MP3/FLAC (build 0.2.0-beta)

- Importazione WAV, MP3 e FLAC; cartelle miste.
- Export default *Stesso formato dell'originale*, oppure WAV PCM24 o MP3
  CBR 128/192/256/320 / VBR Q0-Q9.
- `libmp3lame.dll` opzionale, caricata dinamicamente solo per esportare MP3;
  la GUI si avvia e importa MP3 anche senza la DLL.
- MP3→MP3 e' una nuova codifica lossy, dichiarata nel riepilogo.
- FLAC solo in importazione; il default FLAC e' WAV PCM.
