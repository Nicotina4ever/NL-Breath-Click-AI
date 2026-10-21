# BreathClick Next — Architettura proposta

Data: 21 ottobre 2026
Baseline: commit `35f7946`, snapshot `pre-breathclick-next-2026-10-21`.
Documento di riferimento per l'audit: `docs/NEXT_AUDIT.md`.

**Questo documento è una proposta: non è ancora stata modificata una riga di
codice.** Serve l'approvazione dell'architettura prima di partire.

---

## 1. Obiettivo e forma del prodotto

BreathClick Next è una **applicazione Windows per REAPER**, non una raccolta di
script da configurare. L'utente:

1. installa con un solo `.exe`;
2. apre REAPER e lancia il pannello;
3. seleziona item/tracce, preme **Analizza**;
4. rivede le regioni proposte e le corregge;
5. preme **Applica**.

Il programma deve:

- riconoscere respiri su voci diverse, senza addestramento preliminare;
- non dipendere dai soli candidati DSP;
- non modificare mai i WAV sorgente;
- non spostare la timeline;
- non toccare item o tracce non scelti;
- essere annullabile con un solo Ctrl+Z;
- non bloccare REAPER durante l'analisi;
- funzionare offline, su CPU, senza Python, CMake, Git o Visual Studio.

L'editor standalone e il VST3 **non fanno parte del prodotto**: l'utente lavora
in REAPER. Questo elimina circa 130 KB di GUI e due superfici da mantenere.

---

## 2. Struttura del repository (proposta)

La transizione avviene senza cancellare il vecchio. Fino al collaudo finale
convivono due alberi; il vecchio viene archiviato solo a fine progetto.

```
AI_BreathClick/
  engine/                 nuovo motore C++17
    include/bcnext/
    src/audio/            WAV, resample, hash
    src/dsp/              frame features, click, silenzio (riuso del codice provato)
    src/detect/           candidati, fusione, post-processing
    src/model/            ONNX Runtime, feature extractor Respiro-en, profili
    src/edit/             modello di editing, piano di attenuazione, verifica
    src/protocol/         JSON in/out, job, errori strutturati
    src/cli/              bcnext.exe: analyze, version, selftest, train, eval
    tests/
  reaper/                 pannello e moduli Lua
    BreathClickNext.lua
    bcnext_core.lua       target, tempo, item/take, JSON, job asincroni
    bcnext_edit.lua       anteprima, envelope, undo, verifica
    BreathClickNext_Install.lua
    tests/                mock REAPER + test Python/Lua
  eval/                   ricerca, NON distribuita
    verita/                formato verità, validazione
    metriche.py            matching, recall/precision/FP, finestre complete
    confronta.py           baseline e report
  models/
    generale/              respiro-en.onnx + manifest + hash
  installer/
    payload/               file da installare
    bootstrap/             Program.cs (EXE singolo con ZIP incorporato)
    install.ps1            installa, verifica, disinstalla
    build_release.ps1      costruisce ZIP + Setup.exe + SHA256
    LICENZE.md             notice MIT/BSD/LGPL
  docs/
    NEXT_AUDIT.md
    NEXT_ARCHITETTURA.md   questo documento
    GUIDA_USO.md
    INSTALLAZIONE.md
    TROUBLESHOOTING.md
    TEST_MANUALE_REAPER.md
  legacy/                  (solo a fine progetto) vecchio core/cli/editor/reaper_lua
```

Regola di transizione:

- il vecchio albero resta funzionante fino a P6;
- il nuovo si compila con `engine/CMakeLists.txt` in una build separata;
- a P7 il vecchio viene spostato in
  `da_eliminare/riordino_<data>/legacy_breathclick/` con README di ripristino;
- niente file sciolti in radice; ogni cosa ha una casa.

---

## 3. Architettura del motore

### 3.1 Separazione netta

```
REAPER (Lua)                    bcnext.exe (C++)                 Dati
────────────                    ─────────────────                ─────
selezione item/tracce
      │
      ├─ job JSON ───────────▶  analyze
      │                         ├─ legge WAV (solo lettura)
      │                         ├─ DSP indipendente
      │                         ├─ Respiro-en (ONNX, CPU)
      │                         ├─ fusione + confini
      │                         └─ risultato JSON
      │◀──── polling file ──────┘
      │
      ├─ anteprima regioni
      ├─ correzioni utente
      └─ apply ──▶ envelope di volume (nessun WAV toccato)
```

Il motore non conosce REAPER. Il pannello non conosce il modello. Il contratto
è un JSON versionato, testato da entrambi i lati.

### 3.2 Analisi: tre sorgenti indipendenti

1. **DSP** — le feature di `frame_features`/`breath_detector` già testate:
   livello, flatness, armonicità, centroide, ZCR, bande, pause.
2. **Respiro-en ONNX** — probabilità per frame da 10 ms, indipendente dal DSP:
   è il rilevatore neurale generale. Non riceve i candidati DSP; produce i
   propri.
3. **Candidati larghi** — regioni con armonicità < 0.90 e ≥ 40 ms, utili per
   fiati tonali che il DSP non vede.

I tre risultati vengono **uniti** (non filtrati a catena), deduplicati e
rifiniti sull'inviluppo di energia. Il modello non è più un "secondo parere"
sui soli candidati DSP.

### 3.3 Fusione e calibrazione

Per ogni candidato si calcolano:

- statistiche della probabilità Respiro-en (media, massimo, frazione di frame
  sopra soglia, durata);
- punteggio DSP e le 14 feature di segmento già esistenti;
- contesto: pausa sì/no, livello dei dintorni, distanza dal parlato.

La decisione finale è un **calibratore** (regressione logistica con
regolarizzazione, inizialmente pesi fissi; poi addestrata sulle correzioni
confermate). Il calibratore:

- non è una rete profonda: con i dati disponibili sarebbe overfitting;
- è addestrato solo su esempi esplicitamente accettati/rifiutati;
- viene validato lasciando fuori **intere registrazioni**, non eventi;
- non sostituisce il modello generale: lo corregge.

### 3.4 Modello generale

- `models/generale/respiro-en.onnx` (12 MB, MIT).
- Runtime: ONNX Runtime CPU, `onnxruntime.dll` (MIT), nessuna GPU.
- Feature extractor in C++: mel 128 bande, `n_fft=400`, hop 160 a 16 kHz,
  `power_to_db(ref=max)`, ZCR, varianza mel. Deve essere **identico** a
  `modules.feature_extractor` di Respiro-en; parità verificata con vettori
  dorati prodotti da Python (tolleranza 1e-4).
- Il modello è versionato con SHA-256 nel manifest; il pannello mostra
  versione e hash.
- Se il modello manca o non si carica, l'analisi DSP resta disponibile e il
  pannello lo dice: nessun fallback silenzioso.

### 3.5 Profili personali

Un profilo è un `profile.json` con:

- versione delle feature e del calibratore;
- hash del modello generale usato;
- pesi del calibratore;
- metadati: data, numero di esempi, registrazioni usate, metriche di
  validazione.

Regole:

- attivazione solo se ci sono almeno **20 positivi confermati** e **3
  registrazioni** (soglia iniziale, da rivedere con i dati);
- validazione leave-one-recording-out;
- si attiva solo se migliora il richiamo/F1 su una registrazione tenuta fuori,
  senza peggiorare la precisione oltre una soglia dichiarata;
- il profilo generale resta sempre selezionabile;
- profilo cancellabile e ripristinabile; nessun addestramento automatico.

### 3.6 Dati di correzione

Ogni correzione confermata produce una riga in
`%LOCALAPPDATA%\BreathClickNext\dati\correzioni.jsonl`:

```json
{"schema":1,"file":"...","sha256":"...","model":"respiro-en@hash",
 "candidato":{"inizio":12.34,"fine":12.71,"prob":0.82},
 "decisione":"accettato|rifiutato|aggiunto","genitore":"job-id",
 "data":"2026-10-21T..."}
```

- Solo decisioni esplicite entrano nel dataset.
- Un candidato non rivisto è **unknown** e non viene mai usato come negativo.
- I file originali in `AI_Fiati` non vengono toccati dal programma.
- L'esportazione per la ricerca è un comando separato e produce una copia
  immutabile in `AI_Fiati/valutazione/`.

---

## 4. Motore di editing REAPER (la parte da fare per prima)

### 4.1 Perché non lo split della Fase 2

La Fase 2 divide gli item e cambia il volume della take. Funziona nei mock, ma:

- introduce discontinuità ai bordi (nessun crossfade);
- cambia la struttura del progetto (split visibili, possibili interazioni con
  comping e take);
- l'associazione marker→item vive solo in memoria;
- non è stata provata in REAPER.

Per un de-breather professionale la strada più pulita è **l'envelope di volume
della traccia**, con punti e fade, senza toccare item, take o WAV.

### 4.2 Meccanismo proposto

Per ogni traccia bersaglio:

1. si acquisisce (o si crea) l'envelope `Volume` della traccia;
2. per ogni fiato confermato si inseriscono 4 punti:
   - `inizio - fade` → valore 1.0 (0 dB)
   - `inizio` → valore `10^(dB/20)`
   - `fine` → valore `10^(dB/20)`
   - `fine + fade` → valore 1.0
3. forma lineare (o "slow start/end" da verificare a orecchio);
4. un solo blocco Undo per tutta l'operazione;
5. `PreventUIRefresh` durante la scrittura, `UpdateArrange` alla fine;
6. rilettura dell'envelope per verificare che i punti siano stati scritti.

Fade predefinito: 15 ms, configurabile 5–50 ms. Il fade evita il click.

### 4.3 Perché è sicuro

- **Nessun WAV viene riscritto**: hash prima/dopo identico.
- **Nessun item viene diviso o spostato**: la timeline non cambia.
- **Nessun'altra traccia viene toccata**: ogni envelope appartiene a una sola
  traccia.
- **Nessun'altra regione viene cancellata**: il pannello conosce solo gli ID
  che ha creato in questa sessione.
- **Undo unico**: `Undo_BeginBlock2` / `Undo_EndBlock2`; in caso di errore si
  chiude il blocco e si annulla, segnalando l'esito.

### 4.4 Guardie obbligatorie

Prima di applicare, il pannello verifica:

| Condizione | Azione |
|---|---|
| item cambiato dopo l'anteprima (posizione, lunghezza, offset, rate, sorgente) | rifiuta, chiede nuova anteprima |
| regione fuori dall'item o troppo breve | rifiuta, indica la regione |
| due fiati sovrapposti sullo stesso item | rifiuta |
| un item non bersaglio sulla stessa traccia si sovrappone all'intervallo | rifiuta: l'envelope attenuerebbe anche lui |
| envelope di volume con punti utente nell'intervallo | rifiuta per default (in futuro: modalità merge esplicita) |
| rate ≠ 1 o stretch marker | rifiuta con spiegazione (P1); il supporto rate arriva in P2 dopo i test |
| item MIDI o senza take audio | rifiuta |

Nessun "fallback silenzioso" a split o a taglio: se non è sicuro, non si applica.

### 4.5 Anteprima e correzioni

- Le regioni sono l'anteprima; l'utente può spostarne i bordi, cancellarle,
  aggiungerne con "Annota fiato". Il pannello rilegge **le posizioni attuali**
  al momento di Applica: le correzioni manuali hanno precedenza.
- "Rigenera anteprima" chiede conferma e cancella solo le regioni di questa
  sessione.
- "Pulisci" cancella solo gli ID registrati, mai per prefisso globale.
- I marker restano nel progetto; l'associazione vive in memoria. Se il
  pannello viene chiuso, le regioni restano ma non sono applicabili: si
  ricrea l'anteprima. È un limite accettato in P1; la persistenza arriva in P2.

### 4.6 Taglio / accorciamento (dopo P1)

Il requisito "accorciamento o rimozione" resta nel prodotto, ma **dopo** che
l'attenuazione è collaudata. Progettazione prevista:

- split ai due bordi solo sugli item bersaglio;
- crossfade esplicito ai bordi;
- ripple limitato alla traccia/item, con conferma;
- nessun ripple globale;
- test dedicati a spot consecutivi, BGM e sync.

Fino ad allora `Taglia`/`Dimezza` non sono pulsanti attivi.

### 4.7 Analisi asincrona

`reaper.ExecProcess` blocca. Il pannello userà:

1. una cartella job in `%LOCALAPPDATA%\BreathClickNext\job\<id>`;
2. `os.execute('start "" /B "bcnext.exe" analyze ...')` che ritorna subito;
3. polling con `reaper.defer` su `result.json` / `status.json`;
4. timeout e annullamento (file `cancel` letto dal motore tra i blocchi);
5. nessun file temporaneo accanto ai WAV;
6. un job per sorgente, riuso se lo stesso file compare in più item.

Il pannello resta disegnato e reattivo; lo stato mostra "analisi in corso",
percentuale, file e tempo.

### 4.8 Mappatura tempo

Per ogni item:

```
tempo_timeline = pos_item + (tempo_file - offset_take) / rate
```

- rate = 1 in P1;
- rate ≠ 1 e stretch marker: rifiuto esplicito, poi supporto in P2 con test;
- item ritagliati: le regioni vengono limitate ai bordi dell'item;
- spot consecutivi: ogni evento appartiene all'item in cui **inizia**, non
  viene duplicato;
- stesso file in più item: si analizza una volta, si mappa per item.

---

## 5. Valutazione (prima del modello, non dopo)

### 5.1 Perché la verità attuale non basta

- 31 fiati su 4 file, con marker da 100 ms e punti approssimati;
- 2209/1921/1922 non sono annotati in modo completo;
- 1919 ha tre punti, non regioni;
- i falsi positivi misurati oggi sono un **limite superiore**, non la precisione.

### 5.2 Formato verità per registrazione

`AI_Fiati/valutazione/verita/<file>.json`:

```json
{
  "schema": 1,
  "file": "take.wav",
  "sha256": "...",
  "sample_rate": 48000,
  "annotatore": "nome",
  "data": "2026-10-21",
  "finestre_complete": [[0.0, 30.0], [30.0, 81.4]],
  "eventi": [
    {"tipo": "fiato", "inizio": 6.27, "fine": 6.45, "certezza": "certa"},
    {"tipo": "click", "inizio": 3.59, "fine": 3.61, "certezza": "certa"}
  ],
  "esclusi": [[45.0, 47.0]]
}
```

Regole:

- si misura **solo** dentro `finestre_complete`; fuori è unknown;
- un evento non annotato dentro una finestra completa è un negativo;
- `esclusi` copre parlato sovrapposto, rumore non classificabile, parti non
  revisionate;
- il file di verità è immutabile: si versiona, non si modifica a mano.

### 5.3 Come si produce la verità

Non posso ascoltare l'audio. La verità deve essere prodotta o confermata
dall'utente. Per renderla veloce:

1. il pannello mostra i candidati dell'unione DSP + Respiro-en ad alta
   sensibilità;
2. l'utente accetta / rifiuta / aggiunge / sposta i bordi;
3. marca la finestra come "revisionata completamente";
4. esporta il file di verità.

La verità non viene usata per addestrare il modello che si sta misurando:
le registrazioni di valutazione restano fuori dal training.

### 5.4 Metriche

- matching uno-a-uno con tolleranza di onset e sovrapposizione (la stessa
  funzione per tutti i modelli);
- **recall**, **precision**, **F1**, **FP/minuto**, errore mediano di onset;
- per registrazione, per voce, per tipo di materiale (spot, parlato, rumoroso);
- intervallo di confidenza bootstrap;
- tabella di confronto: DSP, Respiro-en, fusione, profilo personale.

Nessuna affermazione di miglioramento senza questa tabella su registrazioni
tenute fuori.

### 5.5 Criteri di accettazione del riconoscimento

Obiettivi di prodotto, da misurate e non da promettere:

| Modalità | Recall | Precision | Uso |
|---|---:|---:|---|
| Default | ≥ 90% | ≥ 85% | editing rapido |
| Alta sensibilità | ≥ 95% | ≥ 75% | revisione completa, più candidati |

Se non si raggiungono, il modello **non diventa il default**: resta opzionale
e il pannello lo dichiara. Il DSP non viene spento finché non è dimostrato
meglio.

### 5.6 Misura del beneficio reale

Il pannello registra i tempi:

- apertura progetto → anteprima;
- anteprima → applica;
- numero di correzioni manuali.

Confronto su 10 spot: editing manuale vs BreathClick Next. È l'unico numero che
dice se il prodotto serve.

---

## 6. Addestramento e profili

### 6.1 Dati

- Il dataset attuale resta **intoccabile**.
- Le correzioni nuove vanno in un ledger separato; solo le decisioni esplicite
  sono etichette.
- Il dataset di ricerca si costruisce da: verità complete + ledger; i candidati
  non visti restano unknown.
- Split per registrazione, mai per evento.

### 6.2 Addestramento

Due livelli, entrambi controllati:

1. **Ricerca (Python, non distribuito)**: esperimenti su Respiro-en,
   fine-tuning, fusion, feature. Serve a capire, non all'utente.
2. **Prodotto (C++, distribuito)**: addestra solo il calibratore/piccolo MLP
   sulle correzioni dell'utente, con validazione a gruppi e soglie minime.
   Nessuna dipendenza Python per l'utente.

### 6.3 Gate di attivazione

Un profilo personale si installa solo se:

- almeno 20 positivi e 3 registrazioni;
- la validazione leave-one-recording-out migliora il richiamo/F1 rispetto al
  generale;
- la precisione non scende sotto la soglia dichiarata;
- il profilo è versionato, ispezionabile e cancellabile.

Altrimenti il pannello dice "dati insufficienti" e non tocca il modello.

---

## 7. Distribuzione Windows

### 7.1 Contenuto del pacchetto

```
BreathClickNext.exe        motore (CRT statico, x64)
onnxruntime.dll            runtime CPU (MIT)
respiro-en.onnx            modello generale (MIT)
models/…                   manifest + hash
reaper/*.lua               pannello, moduli, installazione azioni
docs/*.md                  guida, installazione, troubleshooting, test
LICENZE.md                 notice
version.json               versione + SHA-256
```

Nessun Python, PyTorch, CMake, Git, Visual Studio, dataset o WAV.

### 7.2 Installer

- `Setup.exe` singolo con payload ZIP incorporato (bootstrap C# già impostato,
  da riscrivere).
- Installa in `%LOCALAPPDATA%\BreathClickNext` (nessun admin).
- Copia gli script in `%APPDATA%\REAPER\Scripts\BreathClickNext`.
- Scrive `BreathClickNext_config.lua` con i percorsi assoluti corretti.
- Crea voce Start Menu e disinstallatore.
- Verifica: esegue `bcnext.exe version` e un `selftest` senza audio; controlla
  che modello e DLL si carichino; scrive un log.
- `-Prova` mostra cosa farebbe senza scrivere.
- `-Disinstalla` rimuove programma e script, **non** i dati utente senza
  conferma.
- Registrazione azioni REAPER: script `BreathClickNext_Install.lua` caricato
  una volta; usa `AddRemoveReaScript` per registrare pannello e azioni. Non si
  scrive a mano in `reaper-kb.ini`.

### 7.3 Requisiti runtime

- Windows 10/11 x64.
- REAPER 7.x.
- ReaImGui installato via ReaPack (non incluso: LGPL, l'utente lo installa).
- Nessuna connessione di rete.

### 7.4 Verifica su macchina pulita

Macchina/VM senza Visual Studio, CMake, Python, Git:

1. doppio clic su `Setup.exe`;
2. installazione senza admin;
3. REAPER → azioni → carica `BreathClickNext_Install.lua` una volta;
4. analisi di un WAV di prova;
5. applica su progetto duplicato;
6. disinstallazione;
7. hash dei file installati uguali al manifest.

Questa prova è **obbligatoria** e non è stata fatta.

---

## 8. Piano di lavoro

L'ordine è deliberato: prima il motore di editing, poi l'AI. Ogni fase ha un
criterio di uscita; non si passa alla successiva se manca.

### P0 — Snapshot e audit (fatto)

- tag, branch, bundle, audit, misure baseline.
- **Uscita:** documenti `NEXT_AUDIT.md`, `NEXT_ARCHITETTURA.md`; repository
  pulito; nessuna modifica ai dati.

### P1 — Motore di editing sicuro, senza AI (MVP)

**La fase più importante.** L'utente segna a mano 10 fiati su 10 spot; il
programma li attenua.

Attività:

- nuovo `reaper/bcnext_core.lua` e `bcnext_edit.lua`;
- risoluzione target (item selezionati → item delle tracce selezionate →
  item sotto cursore solo se unico);
- snapshot item/take/sorgente/posizione/offset/rate;
- lettura regioni manuali `BCN: fiato` e validazione;
- envelope di volume per traccia, 4 punti per fiato, fade;
- guardie della tabella 4.4;
- undo unico, verifica post-scrittura, hash WAV prima/dopo;
- mock REAPER completo + test Python;
- pannello minimale: Analizza (solo regioni manuali per ora), Anteprima,
  Applica, Pulisci.

**Uscita P1:**

- 10/10 applicazioni su 10 spot senza modifiche indesiderate;
- nessun item diviso/spostato; nessun WAV modificato (hash);
- Ctrl+Z ripristina tutto;
- nessun click udibile ai bordi (test manuale con cuffie);
- nessuna modifica alla seconda traccia;
- test mock verdi;
- **test manuale REAPER obbligatorio** su progetto duplicato.

### P2 — Contratto di analisi, item e asincronia

- nuovo `bcnext.exe analyze` con JSON versionato;
- job asincroni, cartella privata, polling, timeout, cancellazione;
- mappatura item ritagliati/spostati/take offset; rate e stretch marker;
- multi-item, multi-traccia, spot consecutivi, stesso file condiviso;
- regioni ritagliate ai bordi item;
- diagnostica (versioni, hash, percorso job, ultimo errore).

**Uscita P2:** analisi di una traccia con 5–10 spot senza blocco UI, senza
regioni fuori item, senza toccare altre tracce; test mock e manuale.

### P3 — Verità e valutazione

- formato verità + validatore;
- pannello "Modalità verità" (accetta/rifiuta/aggiungi/finestra completa);
- `eval/` con matching, metriche, report per registrazione;
- verità completa di almeno **2 registrazioni** (una con 5–10 spot) e di una
  registrazione di un secondo parlante;
- baseline DSP / Respiro-en / fusione sulla stessa verità.

**Uscita P3:** tabella di valutazione riproducibile; nessuna affermazione senza
finestra completa e holdout.

**Blocco esterno:** la verità richiede ascolto e conferma umana. Io posso
costruire lo strumento e proporre i candidati, non ascoltare.

### P4 — Rilevatore neurale generale

- integrazione ONNX Runtime + Respiro-en;
- feature extractor C++ con parità rispetto a Python;
- fusione DSP + Respiro-en + candidati larghi;
- calibrazione iniziale, soglie per modalità default/alta sensibilità;
- benchmark su verità completa, per registrazione e per voce;
- decisione: il modello batte il DSP? Se no, resta opzionale.

**Uscita P4:** criteri 5.5 misurati su audio escluso. Se non raggiunti, la fase
non è "completata": si dichiara il numero vero e si decide.

### P5 — Profili personali e addestramento controllato

- ledger correzioni, export ricerca;
- trainer C++ del calibratore, gate 6.3;
- profili selezionabili, validazione, rollback;
- secondo parlante: riconoscimento utile senza addestramento preliminare.

**Uscita P5:** profilo che migliora una registrazione tenuta fuori senza
peggiorare le altre; altrimenti profilo non attivabile.

### P6 — Packaging Windows

- payload, Setup.exe, install.ps1, verify, licenze;
- test su VM pulita;
- prova di installazione da parte di un utente non tecnico (idealmente un
  collega).

**Uscita P6:** installazione e uso senza strumenti di sviluppo; disinstallazione
pulita; nessuna rete.

### P7 — Pulizia e documentazione

- archiviazione del vecchio albero con README;
- README, guida, troubleshooting, test manuale;
- `STATO_PROGETTO.md` aggiornato;
- rimozione di script pericolosi dall'elenco azioni;
- verifica finale di hash e test.

---

## 9. Matrice di test

### 9.1 Automatici

**Motore C++**

- WAV PCM16/24/float, mono/stereo, 44.1/48/96 kHz;
- mappatura tempo: item spostato, ritagliato, offset, rate;
- fusione candidati: nessun duplicato, nessuna perdita ai bordi;
- JSON: round-trip, campi mancanti, versioni incompatibili;
- piano di attenuazione: 0, 1, 10 fiati; sovrapposizioni; fuori item;
- hash WAV invariato dopo analyze;
- parità feature Respiro-en vs Python (vettori dorati);
- `selftest` senza audio e con audio sintetico.

**Lua (mock REAPER)**

- target: item selezionati, tracce selezionate, cursore unico/ambiguo;
- item cambiato dopo anteprima → rifiuto;
- regione fuori item → rifiuto;
- fiati sovrapposti → rifiuto;
- item non bersaglio sovrapposto sulla stessa traccia → rifiuto;
- envelope esistente con punti utente → rifiuto;
- scrittura 4 punti per fiato, valori e fade corretti;
- un solo Undo; rollback su errore;
- pulizia solo degli ID posseduti;
- job asincrono: polling, timeout, cancellazione, risultato mancante;
- nessuna azione globale sul progetto.

**Evaluator**

- matching uno-a-uno, tolleranze, casi ambigui;
- finestre complete: eventi fuori ignorati;
- metriche e report per file;
- regressione: un modello peggiore non passa.

### 9.2 Manuali (obbligatori, non sostituibili)

Su progetto `.RPP` duplicato con copie dei WAV:

1. **Uno spot**: 3–5 fiati; attenua -12 dB; ascolta; Ctrl+Z.
2. **5–10 spot**: nessuna modifica fra uno spot e l'altro; nessuna regione
   fuori; nessuna traccia spostata.
3. **Collega**: registrazione di un secondo parlante, senza addestramento;
   riconoscimento utile; misura del tempo.
4. **Casi limite**: pause, consonanti aspirate, respiri vicini al parlato,
   microfoni diversi, rumore di fondo, tracce processate.
5. **REAPER**: ripple, auto-crossfade, auto-fade, take offset, item ritagliati,
   più tracce sovrapposte, pannello chiuso/riaperto.
6. **Windows pulito**: installazione, uso, disinstallazione.

Ogni prova va fatta su copie; l'audio originale non si tocca.

---

## 10. Rischi e mitigazioni

| Rischio | Mitigazione |
|---|---|
| Respiro-en non generalizza all'italiano/spot | valutazione su verità completa; DSP resta; fusione; fine-tuning solo dopo i dati |
| Envelope di traccia attenua anche item non bersaglio | guardia di sovrapposizione; rifiuto esplicito |
| Automazione utente esistente | rifiuto se ci sono punti nell'intervallo; merge solo dopo test |
| ONNX Runtime richiede VC++ runtime | DLL ridistribuibili incluse; test su VM pulita |
| Pochi dati per il profilo personale | gate minimo; profilo disattivato se non valida |
| REAPER blocca l'interfaccia | job asincrono con `start /B` e polling |
| Split/taglio pericoloso | non in P1; solo dopo attenuazione validata |
| Verità costruita in modo circolare | verità umana, modello tenuto fuori; nessun candidato usato come etichetta |
| SmartScreen/antivirus | installer non firmato: documentare; hash pubblicato; nessuna rete |

---

## 11. Decisioni richieste prima di implementare

1. **Approvare l'architettura** e l'ordine P1 (editing) → P3 (verità) →
   P4 (AI).
2. **Confermare il meccanismo di attenuazione**: envelope di volume della
   traccia, con rifiuto se un item non bersaglio si sovrappone. Alternative:
   split+crossfade (più invasivo) o take envelope (più complesso da creare).
3. **Confermare il ritiro dell'editor standalone e del VST3** dal prodotto.
4. **Confermare Respiro-en (MIT) come modello generale candidato**, con ONNX
   Runtime; il modello attuale 14→1 viene ritirato.
5. **Confermare che l'utente produrrà/confermerà la verità** per almeno 2
   registrazioni e un secondo parlante: senza ascolto non posso farlo io.
6. **Confermare i criteri 5.5** (default ≥90% recall / ≥85% precision; alta
   sensibilità ≥95% / ≥75%) o indicare altri valori.

---

## 12. Cosa non dichiaro

- Non dichiaro che Respiro-en sia migliore del DSP: i numeri attuali sono
  preliminari e la verità è incompleta.
- Non dichiaro che l'envelope di traccia funzioni in REAPER: è la scelta
  architetturale, va collaudata.
- Non dichiaro che l'installer funzioni su una macchina pulita: non è stato
  provato.
- Non dichiaro raggiunto il 90–95% di recall: oggi, con la verità disponibile,
  la fusione arriva all'80.6% e i falsi positivi non sono misurati.
- Non dichiaro completata nessuna fase finché i test manuali REAPER/Windows
  elencati non sono eseguiti.
