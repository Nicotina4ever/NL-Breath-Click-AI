# BreathClick Studio 0.2.0-beta — workflow multi-file

Questo documento descrive l'ambiente di lavoro introdotto nella release
0.2.0-beta. Non sostituisce la guida utente nel pacchetto.

## 1. Modello di progetto

Il progetto è un file `.bcnproj.json` con schema 1. Contiene:

- elenco ordinato dei file, stato editoriale e conteggi;
- percorso della sessione interna per ogni file, in
  `.breathclick_sessions/`;
- impostazioni di editing (riduzione, fade, crossfade, detector);
- output già prodotti, se presenti.

Le sessioni per file usano il formato esistente `.bcnstudio.json` e
conservano regioni, approvazioni, modalità, correzioni, fade e guadagno. Le
decisioni dell'utente non vengono perse nella riapertura.

L'autosalvataggio usa `%TEMP%\BreathClick\recovery.bcnproj.json`; viene
ripristinato dal menu **Progetto → Riprendi autosalvataggio**. Se il progetto è
salvato, il file di progetto è la fonte primaria.

## 2. Stati

| Stato interno | Significato |
|---|---|
| `da_analizzare` | importato, nessuna analisi |
| `da_revisionare` | analisi fatta, esistono eventi non approvati |
| `approvato` | nessun evento residuo da approvare |
| `elaborato` | esportato con successo |
| `errore` | ultimo errore registrato |

Lo stato è mostrato in italiano nella lista; il JSON conserva il codice
stabile.

## 3. Revisione

La vista onda supporta già selezione multipla di regioni. I comandi:

- `A`/`R`: approva/rifiuta gli eventi selezionati o quello sotto la testina;
- `N`/`P`: evento successivo/precedente;
- `L`: ascolto del contesto;
- `Ctrl+Z`/`Ctrl+Y`: undo/redo delle correzioni (storia di `AudioDocument`);
- trascinamento dei bordi: modifica confini;
- menu **Regioni**: aggiungi, elimina, modalità, margini, approva/rifiuta
  tutti;
- menu **Progetto**: approva tutti gli eventi di tutti i file.

## 4. Editing e crossfade

Il motore condiviso resta lo stesso. `EditPlan` schema 2 supporta Attenua,
Taglia e Dimezza per singolo evento; un progetto può mescolarli.

`Settings::crossfadeMs` attiva un overlap-add sui bordi di Taglia/Dimezza:
- si accorciano i due lati di N campioni;
- si inserisce una fusione equal-power di N campioni;
- l'uscita cala di N campioni per giunzione;
- `EditResult::crossfadeFrames`, `removedSamples` e `TimeMap` documentano
  esattamente la contabilità.

Default GUI: 5 ms. Default CLI/piani esistenti: 0 ms per compatibilità. Il
valore è configurabile in **Rilevamento → Attenuazione e fade**.

## 5. Batch di progetto

Il batch non usa più una finestra separata per la GUI:

1. **Analizza tutti**;
2. revisione;
3. **Elabora ed esporta tutti** in una cartella.

Per ogni file:

- il piano viene costruito dai soli eventi approvati;
- il WAV è scritto su file temporaneo e sostituito atomicamente;
- nomi già esistenti ricevono un suffisso, per non sovrascrivere;
- vengono scritti `.edit.json`, `.plan.json`;
- la cartella riceve `breathclick_export_report.json`.

Un errore su un file non interrompe gli altri. Il lavoro può riprendere dal
progetto salvato o dall'autosalvataggio.

## 6. Marker e adattatore REAPER

`standalone/reaper_adapter.h` è un traduttore puro e testabile:

- `ReaperTimelineScope::Voice`: marker/regioni sulla voce compattata;
- `ReaperTimelineScope::Project`: marker/regioni ancorati alla timeline
  originale, per non spostare le altre tracce.

L'adapter non avvia REAPER, non usa Lua e non modifica il progetto REAPER.
I marker dentro un taglio sono marcati nel nome; la TimeMap resta la fonte
delle posizioni.

## 7. Test automatici rilevanti

- `bc_project_tests`: roundtrip progetto, percorsi relativi, adapter REAPER.
- `bc_studio_project_gui`: salva e riapre un progetto con due WAV, verifica
  sessioni e originali invariati.
- `bc_studio_workflow`: importa 3 WAV, analizza tutti, approva, esporta tutti,
  verifica WAV/report/piani/manifest e originali invariati.
- `bc_studio_edit_engine`: include il crossfade overlap e la contabilità.
- Suite completa: `ctest --test-dir build -C Release --output-on-failure`.

## 8. Limiti reali

- Il collaudo automatico usa segnali sintetici, non materiale professionale.
- Non è stata eseguita una prova su macchina Windows pulita senza Visual
  Studio.
- La fusione AI/DSP resta sperimentale.
- Nessun training è stato avviato.
- Il formato `.bcnproj.json` è schema 1 e non ha ancora migrazione automatica.
- L'ascolto dei raccordi e la qualità percepita restano da valutare a orecchio.
