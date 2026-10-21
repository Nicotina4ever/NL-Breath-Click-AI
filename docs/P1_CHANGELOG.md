# P1 — Changelog dei file

Branch `next`. Commit P1 base: `6871471`.
Correzioni audit: commit successivo (vedi `git log --grep "P1 audit"`).

## Nuovi (P1)

| File | Ruolo |
|---|---|
| `reaper/BreathClickNext.lua` | pannello ReaImGui P1 |
| `reaper/BreathClickNext_config.lua` | configurazione, ID azioni native |
| `reaper/bcnext_core.lua` | target, GUID, regioni, tempo, validazione |
| `reaper/bcnext_envelope.lua` | envelope take/track, punti, fade, verifica |
| `reaper/bcnext_edit.lua` | piano read-only, preflight, undo, rollback, idempotenza |
| `reaper/tests/mock_reaper.py` | mock REAPER per Lupa |
| `reaper/tests/test_p1.py` | 11 test automatici |
| `reaper/tests/P1_REAPER_TEST.lua` | collaudo REAPER con render RMS |
| `reaper/tests/P1_Probe_TakeEnvelope.lua` | sonda envelope |
| `reaper/tests/media/*.wav` | media sintetici, non audio utente |
| `reaper/tests/P1_PROBE_REPORT.txt` | report sonda reale |
| `docs/P1_STATO_E_CONSEGNA.md` | stato, test, limiti, istruzioni |
| `docs/P1_REAPER_ENVIRONMENT_REPORT.md` | resoconto accesso REAPER |
| `docs/P1_CHANGELOG.md` | questo file |

## Correzioni rispetto all'audit indipendente

| Area | Modifica |
|---|---|
| RMS | test REAPER con render prima/dopo e delta relativo, non −32 assoluto |
| track engine | traccia creata all'indice `n`, poi `GetTrack(0,n)` |
| fade | minimo 5 ms; fade 0 rifiutato; punto finale `post` a 1.0 verificato |
| journal | rimosso; idempotenza dai 4 punti esatti; piano read-only |
| undo | `M.annulla` solo se l'ultima descrizione Undo è `BreathClick Next` |
| take identity | GUID obbligatorio, take attiva verificata prima/dopo 40693 |
| owner envelope | `Envelope_GetParentTake/Track` verificato prima e dopo |
| automazioni | punti preesistenti, automation item, bypass/inattivo: rifiuto |
| preflight | nessuna scrittura in `M.pianifica`; test READ |
| focus/selezione | salvataggio e ripristino in `con_contesto`, anche su errore |
| test REAPER | progetto vuoto+pulito, conferma, report timestamp, nessun salvataggio |

## Non modificati

- WAV originali in `materiale_flat/`.
- Dataset, annotazioni, pesi in `AI_Fiati/_lavoro/modello/`.
- Vecchio codice `core/`, `cli/`, `editor/`, `reaper_lua/` (resta fino a P7).

## Verifiche

- `test_p1.py`: **11/11 PASS** (mock, Lua 5.4).
- `P1_PROBE_REPORT.txt`: chunk take/track non funzionante; azione 40406 track
  funzionante; 40693 identificata.
- Test REAPER completo: **da eseguire** (report
  `P1_REAPER_REPORT_<data_ora>.txt`).
