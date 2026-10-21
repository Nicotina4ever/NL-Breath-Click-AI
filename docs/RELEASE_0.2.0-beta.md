# Release 0.2.0-beta — note di consegna

Data: 2026-10-21. Questa release aggiunge il workflow multi-file richiesto per
lavorare su una cartella di spot senza passare da REAPER, script o CLI.

## Cosa è stato aggiunto

- Progetto multi-file `.bcnproj.json` con lista file, stati e sessioni per
  file in `.breathclick_sessions/`.
- Apertura di una cartella WAV e lista integrata nella finestra principale.
- Analisi di tutti i file, revisione rapida, approvazione di gruppo anche su
  tutti i file.
- Salvataggio/riapertura del progetto, autosalvataggio e comando di recupero.
- Esportazione di tutti i file approvati in un colpo solo, con output atomici,
  report `.edit.json`/`.plan.json` e manifest `breathclick_export_report.json`.
- Crossfade overlap-add configurabile per Taglia/Dimezza; la contabilità è
  esplicita in `crossfade_frames` e `removed_samples`.
- Marker/regioni con viste `voice` e `project`; helper di adattatore REAPER
  puro, senza avviare o modificare la DAW.
- Versione 0.2.0-beta; confezione aggiornata.

Il motore condiviso, le modalità Attenua/Taglia/Dimezza, la TimeMap, i testi di
licenza e la garanzia di non modificare i sorgenti sono mantenuti.

## Verifiche automatiche eseguite

- Build Release con Visual Studio 2022 e CMake 3.28.6.
- Suite CTest completa (17 test + workflow/progetto GUI).
- `bc_studio_project_gui`: salvataggio/riapertura di un progetto con due WAV,
  sessioni presenti, originali invariati.
- `bc_studio_workflow`: 3 WAV importati, analizzati, approvati, esportati;
  WAV/report/piani/manifest presenti, originali invariati.
- Prova aggiuntiva su **10 WAV**: 10 uscite, 10 report, manifest con 10 file,
  originali invariati e lista GUI con 10 righe.
- `bc_studio_edit_engine`: crossfade con overlap e contabilità campioni.
- Scorciatoia `A` verificata sulla GUI: selezione di tutti gli eventi,
  approvazione di gruppo e stato `3/3`.
- Pacchetto estratto: `selftest`, workflow e lista GUI verificati.

## Limiti

- Le prove automatiche usano WAV sintetici; il collaudo su doppiaggio reale
  resta manuale.
- Non è stata eseguita una prova su macchina Windows pulita senza Visual
  Studio; non viene dichiarata.
- La fusione AI/DSP resta sperimentale e non è stata addestrata.
- REAPER non è stato avviato né modificato.
- È ancora una release candidata, non un installer certificato.

## Push

Nessun push GitHub è stato eseguito. La cronologia locale completa non va
pubblicata; usare lo snapshot pulito e attendere autorizzazione esplicita.
