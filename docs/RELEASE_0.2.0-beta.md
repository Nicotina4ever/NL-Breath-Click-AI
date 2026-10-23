# Release 0.2.0-beta — note di consegna

Data: 2026-10-22. Questa build corregge l'usabilità della GUI dopo la prova
dell'utente: il motore era corretto ma il flusso di revisione non era quello
richiesto.

## Cosa è cambiato

- **Nessuna approvazione evento per evento.** Dopo l'analisi tutti gli eventi
  sono inclusi automaticamente nel piano; l'utente corregge solo le eccezioni.
  Le proposte automatiche sono salvate come `state = proposed`,
  `training_eligible = false`, non come etichette di training.
- **Canc esclude, non elimina.** L'evento resta nel progetto, visibile e
  reincludibile con `A` o **Includi**. **Elimina definitivamente** è separato.
- Pannello contestuale: stato, inizio/fine, durata, intervento, fade, pulsanti
  Includi/Escludi, correzione numerica, modalità e contatori
  Rilevati/Inclusi/Esclusi/Manuali.
- Mouse: clic seleziona, centro trascina l'intera regione, bordi regolano i
  confini, cursori dedicati; le regioni corte restano afferrabili e i bordi
  diventano attivi con lo zoom.
- Zoom orizzontale con rotella/`Ctrl+rotella`, pulsanti `+`/`−`/Adatta,
  ancorato al puntatore o alla regione; zoom verticale indipendente
  `1×/2×/4×/8×` solo visivo; comando **Vai al respiro selezionato** (`G`).
- Legenda sempre visibile, tooltip e finestra completa **F1**.
- Dialogo cartelle moderno `IFileOpenDialog` con percorso modificabile,
  Unicode/spazi, cartelle sincronizzate e ultima cartella ricordata.
- Modalità globale Attenua/Taglia/Dimezza su tutti gli inclusi; eccezioni
  per evento/gruppo conservate.
- Riepilogo globale unico prima dell'esportazione (eventi, inclusi, esclusi,
  manuali, durata tagliata stimata) e una sola conferma.
- Visualizzazione delle regioni non basata solo sul colore: etichette
  `OK incluso`, `OK applicato`, `X escluso`, cornice di selezione, bordo.
- Il progetto creato da una sessione senza traccia ora compare nella lista ed
  è esportabile.
- Stabilità: i pulsanti/trackbar del pannello inoltrano correttamente i comandi
  alla finestra principale.

## Verifiche automatiche eseguite

- Build Release con Visual Studio 2022 e CMake 3.28.6.
- **21/21 test CTest** superati.
- `bc_studio_gui_interaction`: sessione con due respiri; clic, trascinamento
  centro, bordo sinistro, bordo destro, `Canc`, `R`/`A`, pulsanti contestuali,
  modalità singola e globale, anteprima, zoom verticale/orizzontale, dialogo
  cartelle moderno `IFileOpenDialog`, originali invariati.
- `bc_studio_bulk_events`: **600 eventi automatici inclusi esportati** con
  `operations = 600`, senza approvazioni individuali.
- `bc_studio_workflow`: 3 WAV analizzati ed esportati **senza** chiamare
  approvazioni; WAV/report/piani/manifest presenti, originali invariati.
- `bc_studio_project_gui`: salvataggio/riapertura di un progetto con due WAV,
  sessioni presenti, originali invariati.
- Prova aggiuntiva su **10 WAV reali** in `materiale_flat`: 10 uscite WAV,
  10 report, manifest con 10 file, originali non modificati.
- `bc_studio_edit_engine`: crossfade con overlap e contabilità campioni.

## Limiti

- Le prove automatiche usano anche WAV sintetici; il collaudo su doppiaggio
  reale e il giudizio d'ascolto dei raccordi restano manuali.
- Non è stata eseguita una prova su macchina Windows pulita senza Visual
  Studio; non viene dichiarata.
- La selezione esplicita del dispositivo audio di uscita non è ancora esposta:
  si usa il dispositivo predefinito di Windows. ASIO/Apollo/REAPER non sono
  toccati.
- La fusione AI/DSP resta sperimentale e non è stata addestrata.
- REAPER non è stato avviato né modificato.
- È ancora una release candidata, non un installer certificato.

## Push

Nessun push GitHub è stato eseguito. La cronologia locale completa non va
pubblicata; usare lo snapshot pulito e attendere autorizzazione esplicita.


## Aggiornamento MP3/FLAC (build 0.2.0-beta)

- Importazione WAV, MP3 e FLAC; cartelle miste.
- Export default *Stesso formato dell'originale*, oppure WAV PCM24 o MP3
  CBR 128/192/256/320 / VBR Q0-Q9.
- `libmp3lame.dll` opzionale, caricata dinamicamente solo per esportare MP3;
  la GUI si avvia e importa MP3 anche senza la DLL.
- MP3→MP3 e' una nuova codifica lossy, dichiarata nel riepilogo.
- FLAC solo in importazione; il default FLAC e' WAV PCM.
