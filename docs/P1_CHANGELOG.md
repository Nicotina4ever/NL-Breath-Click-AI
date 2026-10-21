# P1 — Changelog dei file

Branch `next`. Commit P1: `6871471` ("P1: motore editing REAPER sicuro,
envelope take/track, pannello e test").

## Nuovi

| File | Ruolo |
|---|---|
| `reaper/BreathClickNext.lua` | pannello ReaImGui P1 |
| `reaper/BreathClickNext_config.lua` | configurazione, ID azioni native |
| `reaper/bcnext_core.lua` | target, GUID, regioni, tempo, validazione |
| `reaper/bcnext_envelope.lua` | envelope take/track, punti, fade, verifica |
| `reaper/bcnext_edit.lua` | piano, preflight, undo, rollback, journal |
| `reaper/tests/mock_reaper.py` | mock REAPER per Lupa |
| `reaper/tests/test_p1.py` | 8 test automatici |
| `reaper/tests/P1_REAPER_TEST.lua` | collaudo REAPER |
| `reaper/tests/P1_Probe_TakeEnvelope.lua` | sonda envelope |
| `reaper/tests/media/*.wav` | media sintetici, non audio utente |
| `reaper/tests/P1_PROBE_REPORT.txt` | report sonda reale |
| `docs/P1_STATO_E_CONSEGNA.md` | stato, test, limiti, istruzioni |
| `docs/P1_REAPER_ENVIRONMENT_REPORT.md` | resoconto accesso REAPER |
| `docs/P1_CHANGELOG.md` | questo file |

## Modificati

| File | Modifica |
|---|---|
| `docs/NEXT_ARCHITETTURA.md` | revisione 2: standalone Studio, motore condiviso, roadmap |
| `docs/NEXT_AUDIT.md` | matching coerente, editor da valutare, tabelle corrette |
| `STATO_PROGETTO.md` | nota di stato P1 |

## Non modificati

- WAV originali in `materiale_flat/`.
- Dataset, annotazioni, pesi in `AI_Fiati/_lavoro/modello/`.
- Vecchio codice `core/`, `cli/`, `editor/`, `reaper_lua/` (resta per riferimento
  fino alla migrazione P7).

## Verifiche

- `test_p1.py`: 8/8 PASS (mock, Lua 5.4).
- `P1_PROBE_REPORT.txt`: chunk take/track non funzionante; azione 40406 track
  funzionante; 40693 identificata.
- Test REAPER completo: **da eseguire** (report atteso
  `P1_REAPER_REPORT.txt`).
