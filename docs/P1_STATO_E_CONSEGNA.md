# P1 — Stato, consegna e limiti

Data: 21 ottobre 2026
Branch: `next`
Commit P1 base: `6871471`
Correzioni audit: `ada7147`
Correzioni verifica: `4c9e9af`
Baseline: `35f7946` + snapshot `pre-breathclick-next-2026-10-21`.

## 1. Cosa comprende P1

P1 costruisce il **motore di editing REAPER sicuro**, senza AI:

- risoluzione degli item/tracce bersaglio;
- lettura delle regioni `BCN: fiato` create a mano;
- verifica di item/take/sorgente/posizione/offset/rate con GUID;
- attenuazione mediante **envelope di volume**, con fade e verifica dei punti;
- undo unico, rollback esplicito, idempotenza senza journal esterno;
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
  bcnext_edit.lua              piano read-only, preflight, undo, rollback, idempotenza
  tests/
    mock_reaper.py             mock REAPER per Lupa/Lua 5.4
    test_p1.py                 13 scenari automatici
    P1_REAPER_TEST.lua         collaudo REAPER (progetto sintetico, render RMS)
    media/                     WAV sintetici (non audio utente)
docs/
  P1_STATO_E_CONSEGNA.md       questo documento
  P1_REAPER_ENVIRONMENT_REPORT.md  resoconto accesso a REAPER
  P1_CHANGELOG.md              elenco file e commit
```

## 3. Test automatici

`reaper/tests/test_p1.py` (Lupa/Lua 5.4, mock REAPER): **13/13 PASS**.

| test | copre |
|---|---|
| A | 3 respiri, 12 punti, fade, post a 1.0, idempotenza, Undo, Redo, riapplica |
| B | 10 spot, 10 envelope, applicazione selettiva |
| C | take engine con item sovrapposto non bersaglio; seconda traccia intatta |
| D | automazione preesistente, bypass, inattiva, automation item, punti ai bordi: **rifiuto** |
| E | bordi spostati, regione cancellata, regione aggiunta |
| F | doppio clic, Undo estraneo rifiutato, rollback, take attiva cambiata |
| G | rate/MIDI, fade 0, fade al bordo, take offset, take multiple |
| IDENT | take attiva cambiata e proprietario envelope verificati |
| READ | il piano non scrive punti, selezione, Undo o journal |
| STATIC | controllo statico dello script REAPER (RMS relativo, track nuova, report timestamp, guardie) |
| RESTORE | selezione, traccia e focus ripristinati dopo azione fallita |
| REALTEST | esegue davvero le funzioni dello script REAPER: B1 (ombra di `ok`) e B2 (0 truthy) |
| TRACK | track engine applica/annulla e rifiuta item sovrapposti |

Riproduzione:

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick\reaper\tests
K:\AI\Auto_Editing\python_win\python.exe test_p1.py
```

Sono test di contratto: **non provano REAPER reale**, non provano l'ascolto e
non provano l'installer.

## 4. Correzioni rispetto all'audit indipendente

| Problema audit | Correzione |
|---|---|
| RMS assoluto −32 dB, errato | il test REAPER rende un intervallo **prima e dopo** e verifica `RMS_dopo - RMS_prima ≈ -12 dB`; il WAV sintetico ha RMS ≈ −23.02 dBFS |
| `InsertTrackAtIndex` void | il test usa `n = CountTracks` e `GetTrack(0, n)`; il track engine non tocca l'ultima traccia esistente |
| fade=0 senza ritorno | fade minimo 5 ms; fade 0 rifiutato nel piano e in `E.attenua`; il punto `post` torna a 1.0 ed è verificato |
| journal dopo Undo | journal rimosso; l'idempotenza si basa sui **4 punti esatti** (tempi/valori); `M.pianifica` non scrive nulla |
| Annulla generico | `M.annulla` chiama Undo solo se la descrizione dell'ultima operazione contiene `BreathClick Next` |
| take attiva non verificata | snapshot con GUID take obbligatorio; verifica prima/dopo l'azione 40693; proprietario `Envelope_GetParentTake` |
| curve non lineari/appiattite | qualunque automazione preesistente viene **rifiutata**, non modificata; automation item, bypass e inattivo rifiutati |
| preflight non read-only | `M.pianifica` non crea envelope, non scrive journal, non cambia selezione; test READ lo verifica |
| selezioni/focus non ripristinati | `con_contesto` salva/ripristina item, tracce, envelope selezionato e modalità focus anche su errore |
| script REAPER non sicuro | progetto nuovo/vuoto (tracce, item, marker, Undo, dirty), conferma, report con timestamp e `SESSION_ID`, nessun salvataggio, nessun report sovrascritto |
| B1: `ok` ombreggiato | `local annullato`; il test REALTEST esegue davvero `test_undo_estraneo` |
| B2: 0 truthy | `verifica_applicazione` richiede `n == 12` e `err == nil`; il test REALTEST passa 0 e si aspetta FAIL |
| M1 render | WAV PCM 24 bit, master mix, 48 kHz mono, verifica header/file, restore di tutti parametri, errori espliciti |
| vecchia sonda | archiviata in `da eliminare/riordino_2026-10-21/script_pericolosi/`, rimossa dal percorso di test |

## 5. Collaudo REAPER: cosa è stato realmente osservato

Sonde reali precedenti su REAPER 7.82/x64, progetto dell'utente, senza salvataggio. La vecchia sonda e il suo report sono stati archiviati in `K:\AI\Auto_Editing\da eliminare\riordino_2026-10-21\script_pericolosi\` e non fanno parte del percorso di collaudo.

| verifica | esito |
|---|---|
| Chunk item con una sola take | letto: niente `<TAKE`, `GUID` a livello item |
| Creazione take envelope inserendo `<VOLENV2>` nel chunk | **FALLITA**: REAPER accetta il chunk ma non crea l'envelope |
| Creazione track envelope inserendo `<VOLENV2>` nel chunk | **FALLITA** |
| Azione 40406 (track volume envelope) | **FUNZIONA** |
| Azione 40693 (take volume envelope) | **IDENTIFICATA** nell'action list di REAPER 7.82 |
| Implementazione attuale | take: 40693; track: 40406; niente chunk |
| Test completo `P1_REAPER_TEST.lua` | **NON ANCORA ESEGUITO** dopo le correzioni |

Quindi:

- **track envelope**: creazione verificata; attenuazione, fade, undo e
  multi-traccia non ancora verificati in REAPER;
- **take envelope**: creazione via 40693 implementata ma **non verificata**;
  la coordinata dei punti (tempo item vs progetto) va confermata dal test;
- **RMS reale**: il test usa un render, ma il risultato non è ancora noto;
- **nessuna dichiarazione di funzionamento audio** finché il test non viene
  eseguito e ascoltato.

## 6. Collaudo manuale richiesto (una sola esecuzione)

L'agente non avvia REAPER. L'utente esegue:

1. apre REAPER;
2. apre un **nuovo progetto vuoto** (File → New project tab), non un progetto
   reale e non un progetto con modifiche non salvate;
3. Azioni → Mostra elenco azioni → ReaScript: Carica...
   sceglie
   `K:\AI\Auto_Editing\AI_BreathClick\reaper\tests\P1_REAPER_TEST.lua`;
4. preme Esegui e conferma il messaggio;
5. il test crea tracce/item sintetici, esegue un render prima/dopo, prova
   fade, automazione preesistente, track engine e preflight; scrive
   `P1_REAPER_REPORT_<data_ora>.txt` nella cartella `tests/`;
6. **non salva** il progetto.

Il report è la prova. I punti da leggere:

- `ESITO`, `SESSION_ID`, `PASSATI`, `FALLITI`, `SALTATI`;
- `RMS_PRIMA_DBFS`, `RMS_DOPO_DBFS`, `RMS_DELTA_DB` (atteso circa −12),
  `RMS_FORMATO_PRIMA/DOPO` (PCM 24 bit, 48 kHz, mono), `RMS_PRIMA_PLAUSIBILE`;
- `A_PUNTI_12`, `A_TUTTI_ITEM`, `A_ITEM_NON_MOSSI`;
- `C_TRACK2_INTATTA`;
- `F_SECONDO_CLIC`, `F_NESSUNA_SCRITTURA`, `F_UNDO`, `F_UNDO_ESTRANEO`;
- `D_RIFIUTO_AUTOMAZIONE`, `D_NESSUNA_MODIFICA`;
- `G_FADE_ZERO`, `G_FADE_BORDO`, `G_RATE_RIFIUTATO`, `G_MIDI_RIFIUTATO`,
  `G_REGIONE_FUORI`;
- `TRACK_APPLICA`, `TRACK_OWNER`, `TRACK_DB`, `TRACK_TAKE_INTATTA`.

Dopo il test automatico serve comunque **l'ascolto manuale** delle transizioni
su un WAV di voce reale **copiato**: il test sintetico non sostituisce
l'ascolto.

## 7. Limiti dichiarati di P1

- Rate dell'item diverso da 1 e stretch marker: **rifiutati**.
- Item MIDI: rifiutati.
- Item senza take audio: rifiutati.
- Automazione preesistente (punti, automation item, envelope bypassato o
  inattivo): **rifiutata**, non modificata. P1 non fa merge di curve utente.
- Fade minimo 5 ms; fade 0 non ammesso.
- Fino alla verifica REAPER, la coordinata del take envelope è assunta
  relativa all'item; se il test la smentisce, il motore take va bloccato e si
  usa il track envelope.
- Il journal è stato rimosso: l'idempotenza è dedotta dai punti; se l'utente
  modifica i punti, P1 rifiuta invece di indovinare.
- **Editing incrementale non supportato in P1.** Dopo aver applicato un primo
  gruppo di respiri a un item, aggiungere un nuovo respiro e riapplicare viene
  rifiutato (`l'envelope contiene automazione o punti non riconosciuti`).
  Per P1: annulla la prima applicazione, oppure usa item separati. La gestione
  “eventi già applicati + nuovi eventi” è esplicitamente rinviata a P2.
- **Persistenza eventi→item non supportata in P1.** Le regioni sono globali e
  l'associazione con l'item vive in memoria nel pannello; chiudendolo serve una
  nuova anteprima. Non è promesso il recupero delle annotazioni dopo riavvio.
- **Validazione acustica non ancora eseguita.** I punti dell'envelope e i test
  mock non dimostrano attenuazione reale, fade senza click o comportamento al
  cambio take; servono report REAPER e ascolto su una copia.
- Associazioni marker→item in memoria del pannello; chiuso il pannello serve
  una nuova anteprima.
- Nessun crossfade o taglio: P1 attenua soltanto.
- Nessun installer, nessuna standalone, nessuna AI.

## 8. Criterio di uscita P1

P1 è consegnato quando:

1. `test_p1.py` passa 13/13;
2. il report REAPER ha `ESITO=COMPLETATO` e `FALLITI=0`, con `RMS_DELTA_DB`
   vicino a −12, Undo e seconda traccia verificati;
3. l'utente ascolta le transizioni su un progetto duplicato e conferma che non
   ci sono click, tagli o spostamenti;
4. il commit locale è identificabile e ripristinabile.

Fino ad allora P1 è **in corso**, non completato.
