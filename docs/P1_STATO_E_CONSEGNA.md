# P1 — Stato, consegna e limiti

Data: 21 ottobre 2026
Branch: `next`
Commit P1: `6871471`
Baseline: `35f7946` + snapshot `pre-breathclick-next-2026-10-21`.

## 1. Cosa comprende P1

P1 costruisce il **motore di editing REAPER sicuro**, senza AI:

- risoluzione degli item/tracce bersaglio;
- lettura delle regioni `BCN: fiato` create a mano;
- verifica di item/take/sorgente/posizione/offset/rate con GUID;
- attenuazione mediante **envelope di volume**, con fade e valori relativi
  all'automazione esistente;
- undo unico, rollback esplicito, idempotenza;
- pannello ReaImGui minimo;
- test mock e collaudo REAPER.

Non comprende AI, installer, standalone, training o riordino massivo.

## 2. File P1

```
reaper/
  BreathClickNext.lua          pannello (Analizza, Annota, Ascolta, Applica, Annulla)
  BreathClickNext_config.lua   configurazione, azioni native 40406/40693
  bcnext_core.lua              target, GUID, regioni, tempo, validazione
  bcnext_envelope.lua          envelope take/track, punti, fade, verifica
  bcnext_edit.lua              piano, preflight, undo, rollback, journal
  tests/
    mock_reaper.py             mock REAPER per Lupa/Lua 5.4
    test_p1.py                 8 scenari automatici
    P1_REAPER_TEST.lua         collaudo REAPER (progetto sintetico)
    P1_Probe_TakeEnvelope.lua  sonda diagnostica take/track envelope
    media/                     WAV sintetici (non audio utente)
    P1_PROBE_REPORT.txt        report reale delle sonde
docs/
  P1_STATO_E_CONSEGNA.md       questo documento
  P1_REAPER_ENVIRONMENT_REPORT.md  resoconto accesso a REAPER
```

## 3. Test automatici

`reaper/tests/test_p1.py` (Lupa/Lua 5.4, mock REAPER):

| test | copre | esito |
|---|---|---|
| A | 3 respiri, -12 dB, 15 ms, punti, idempotenza, undo | **PASS** |
| B | 10 spot/item, applicazione selettiva | **PASS** |
| C | due tracce sovrapposte, seconda intatta | **PASS** |
| D | automazione preesistente preservata; punto interno rifiutato | **PASS** |
| E | bordi spostati, regione cancellata, regione aggiunta | **PASS** |
| F | doppio clic, undo, errore con rollback | **PASS** |
| G | rate/MIDI rifiutati, take offset, take multiple | **PASS** |
| TRACK | motore track, rifiuto item sovrapposti | **PASS** |

Riproduzione:

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick\reaper\tests
K:\AI\Auto_Editing\python_win\python.exe test_p1.py
```

Sono test di contratto: **non provano REAPER reale**, non provano l'ascolto e
non provano l'installer.

## 4. Collaudo REAPER: cosa è stato realmente osservato

Probe reali su REAPER 7.82/x64, progetto dell'utente, senza salvataggio.

| verifica | esito |
|---|---|
| Chunk item con una sola take: formato reale letto | OK: niente `<TAKE`, `GUID` a livello item |
| Creazione take envelope inserendo `<VOLENV2>` nel chunk | **FALLITA**: REAPER accetta il chunk ma non crea l'envelope |
| Creazione track envelope inserendo `<VOLENV2>` nel chunk | **FALLITA** |
| Azione 40406 (traccia: envelope volume visibile) | **FUNZIONA**: crea il track envelope |
| Azione 40693 (presa: envelope volume on/off) | **IDENTIFICATA** nell'action list di REAPER 7.82 |
| Implementazione attuale | take: 40693; track: 40406; niente chunk |
| Test completo P1_REAPER_TEST | **NON ANCORA ESEGUITO** con l'implementazione a action |

Quindi:

- **track envelope**: la creazione è verificata; attenuazione, fade, undo e
  multi-traccia non sono ancora verificati;
- **take envelope**: la creazione via 40693 è implementata ma **non ancora
  verificata**; la coordinate dei punti (tempo item vs tempo progetto) va
  confermata dalla sonda/test;
- **nessuna dichiarazione di funzionamento audio** finché il test completo non
  viene eseguito e ascoltato.

## 5. Collaudo manuale richiesto (una sola esecuzione)

L'agente non avvia REAPER. L'utente esegue:

1. apre REAPER;
2. apre un **nuovo progetto vuoto** (File → New project tab), non un progetto
   reale;
3. Azioni → Mostra elenco azioni → ReaScript: Carica...
   sceglie
   `K:\AI\Auto_Editing\AI_BreathClick\reaper\tests\P1_REAPER_TEST.lua`;
4. preme Esegui;
5. il test crea tracce/item sintetici, applica, misura l'audio, prova undo e
   preflight, e scrive
   `K:\AI\Auto_Editing\AI_BreathClick\reaper\tests\P1_REAPER_REPORT.txt`;
6. **non salva** il progetto.

Il report è la prova. I punti da leggere:

- `A_B_APPLICA`, `A_B_APPLICATI`, `A_DB_12`;
- `A_MISURA_AUDIO` (atteso circa -32 dB: tono a -20 dBFS attenuato di -12);
- `C_TRACK2_ENV`, `C_TRACK2_AUDIO`;
- `F_SECONDO_CLIC`, `F_UNDO`;
- `D_PUNTO_UTENTE`, `D_ATTENUAZIONE_RELATIVA`;
- `G_RATE_RIFIUTATO`, `G_MIDI_RIFIUTATO`, `G_REGIONE_FUORI`;
- `TRACK_APPLICA`, `TRACK_ENV`, `TRACK_DB`;
- `PASSATI`, `FALLITI`.

Dopo il test automatico serve comunque **l'ascolto manuale** delle transizioni
e una prova su un progetto duplicato con 5–10 spot e una seconda traccia. Il
test automatico non sostituisce l'ascolto.

## 6. Limiti dichiarati di P1

- Rate dell'item diverso da 1 e stretch marker: **rifiutati** esplicitamente.
- Item MIDI: rifiutati.
- Item senza take audio: rifiutati.
- Fino a quando la coordinata del take envelope non è verificata, il motore
  take è da considerare sperimentale; il track envelope è il ripiego.
- Con automazione preesistente: se c'è un punto utente **dentro** l'intervallo
  di attenuazione, l'operazione si rifiuta; non c'è ancora merge avanzato.
- Il journal di idempotenza vive nel progetto; dopo undo le voci vengono
  considerate scadute e rimosse se i punti non ci sono più.
- L'associazione marker→item vive in memoria del pannello; chiuso il pannello
  le regioni restano ma vanno ricaricate con una nuova anteprima.
- Nessun crossfade o taglio: P1 attenua soltanto, non sposta la timeline.
- Nessun installer, nessuna standalone, nessuna AI: fasi successive.

## 7. Changelog P1

Vedere `docs/P1_CHANGELOG.md` per l'elenco dei file e il commit.

## 8. Criterio di uscita P1

P1 è consegnato quando:

1. `test_p1.py` passa 8/8;
2. `P1_REAPER_REPORT.txt` mostra tutti i PASS, in particolare misura audio,
   undo e seconda traccia;
3. l'utente ascolta le transizioni su un progetto duplicato e conferma che non
   ci sono click, tagli o spostamenti;
4. il commit locale è identificabile e ripristinabile.

Fino ad allora P1 è **in corso**, non completato.
