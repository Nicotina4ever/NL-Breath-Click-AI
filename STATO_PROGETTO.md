# Stato corrente — NL Breath Click Studio 1.0.0

Release **1.0.0 stabile** pubblicata su GitHub (Nicotina4ever/NL-Breath-Click-AI,
tag `v1.0.0`, branch `codex/breath-mouth-rc3`). Versione nel binario, action
REAPER, pannello e manifest: 1.0.0.

## Come si usa

- **Standalone**: esegui l'eseguibile, importa un `.wav`, analizza i respiri,
  applica la riduzione (attenuazione/eliminazione/dimezzamento) sulle regioni.
  I marker nativi possono essere spostati dall'utente; il motore rilegge le
  posizioni correnti dei marker, non quelle memorizzate.
- **REAPER**: action `NL_Breath_Click_Studio` apre il pannello. Analisi,
  selezione regioni, applicazione e apprendimento dagli etichette.

## Test e verifiche

- **42/42 CTest Release PASS** (nessuno saltato).
- Test marker-move standalone: `standalone/tests/test_edit_engine.py` PASS
  (espansione/restringimento, taglio alle nuove posizioni, sorgente intatta).
- Test REAPER marker-move su audio reale: `reaper/tests/current_regions.lua`
  **PASS** su una copia reale da `materiale_flat` (harness isolato, opt-in,
  fuori CTest). Verifica: spostamento marker nativo -> apply -> il motore usa la
  posizione spostata; export apprendimento rilegge i bordi corretti; save/reopen
  preserva il bordo corretto in campioni sorgente.
- Collaudo CLI su 3 copie reali da `materiale_flat` (originali intatti):
  analyze + process, -12 dB sui respiri, fuori intervalli 0.000 dB.

## Dati e archivi

- Audio originali in `materiale_flat`: **mai modificati**, solo copie nei test.
- Dati di addestramento in `AI_BreathClick/AI_Fiati/_lavoro/modello`:
  **intoccabili** (dataset, pesi, rete, annotazioni), esclusi da Git.
- Archivio riordino unificato in `K:\AI\Auto_Editing\da eliminare\` (radice,
  canonico) con `INVENTARIO.tsv` e `README.md`. I due vecchi archivi
  (`da_eliminare` nel repo e file wav spaiati in radice) sono stati consolidati
  qui il 2026-12-16.
- Cronologia completa dei stati precedenti: `docs/STORICO_STATO.md`.

## Prossima azione

Ascolto professionale umano e verifica su Windows pulito/DPI. Nessun altro
blocco tecnico noto.
