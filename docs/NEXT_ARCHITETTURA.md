> **Stato 21/10/2026:** il lavoro REAPER P1 è congelato sul branch locale
> `reaper-p1-congelato-2026-10-21`. La priorità è BreathClick Studio: motore
> condiviso implementato in `standalone/`, pipeline e GUI funzionanti; guida in
> `docs/BREATHCLICK_STUDIO_GUIDA.md`. Questo documento resta il riferimento
> architetturale, non lo stato operativo.

# BreathClick Next — Architettura

Data: 21 ottobre 2026
Baseline: commit `35f7946`, snapshot `pre-breathclick-next-2026-10-21`.
Documento di riferimento per l'audit: `docs/NEXT_AUDIT.md`.

**Revisione 2 (21/10/2026):** architettura approvata con due integrazioni:
applicazione standalone "BreathClick Studio" accanto al pannello REAPER, e
apprendimento personalizzato gestito dalla standalone. Le due interfacce
condividono lo stesso motore; il VST3 resta fuori perimetro. P1 non cambia:
la priorità resta la sicurezza dell'editing REAPER. Il dettaglio della
revisione è nell'Appendice A.

---

## 1. Obiettivo e forma del prodotto

BreathClick Next è una **applicazione Windows** per togliere i respiri dal
voice over, composta da **due interfacce sullo stesso motore**:

1. **BreathClick per REAPER** — lavoro quotidiano dentro la sessione:
   seleziona item/tracce, **Analizza**, rivede, **Applica**. L'audio originale
   non viene mai riscritto; l'editing è un'automazione annullabile.
2. **BreathClick Studio** — applicazione standalone Windows per lavorare
   senza REAPER: singoli WAV o cartelle, coda batch, forma d'onda e
   spettrogramma, ascolto A/B, correzione manuale, esportazione di nuove copie,
   salvataggio delle sessioni di revisione, profili vocali, raccolta
   annotazioni, valutazione dei modelli e addestramento controllato.

Il programma deve:

- riconoscere respiri su voci diverse, senza addestramento preliminare;
- non dipendere dai soli candidati DSP;
- non modificare mai i WAV sorgente;
- non spostare la timeline in REAPER;
- non toccare item o tracce non scelti;
- essere annullabile con un solo Ctrl+Z in REAPER;
- non bloccare REAPER durante l'analisi;
- funzionare offline, su CPU, senza Python, CMake, Git o Visual Studio;
- mantenere i dati audio degli utenti in locale, senza upload automatici.

Il VST3 **non fa parte del prodotto** in questa fase. L'editor standalone
esistente non viene eliminato a priori: il suo codice va valutato e, se
conviene, recuperato (Appendice A.4).

---

## 2. Struttura del repository (proposta)

La transizione avviene senza cancellare il vecchio. Fino al collaudo finale
convivono due alberi; il vecchio viene archiviato solo a fine progetto.

```
AI_BreathClick/
  engine/                 motore condiviso C++17, indipendente dalle GUI
    include/bcnext/
    src/audio/            WAV, resample, hash
    src/dsp/              frame features, click, silenzio (riuso del codice provato)
    src/detect/           candidati, fusione, post-processing
    src/model/            ONNX Runtime, feature extractor Respiro-en, profili
    src/edit/             modello di editing, piano di attenuazione, verifica
    src/protocol/         JSON versionato: eventi, piani, job, errori
    src/cli/              bcnext.exe: analyze, render, version, selftest, train
    tests/
  reaper/                 SOLO UI e adattatori REAPER
    BreathClickNext.lua
    bcnext_core.lua       target, tempo, item/take, JSON, job asincroni
    bcnext_edit.lua       anteprima, envelope, undo, verifica
    BreathClickNext_Install.lua
    tests/                mock REAPER + test Python/Lua
  standalone/             BreathClick Studio (Windows)
    src/waveform/         riuso valutato del vecchio waveform_view
    src/audio/            riuso valutato del vecchio audio_player
    src/ui/               shell, coda batch, revisione, profili
    src/batch/            sessioni, ripresa, export
    tests/
  training/               ricerca e addestramento, NON nell'interfaccia normale
    dataset/               builder da verità + correzioni
    trainer/               calibratore, valutazione, export profilo
    tools/                 script di ricerca (Python/PyTorch)
  eval/                   valutazione indipendente, NON distribuita
    verita/                formato verità, validazione
    metriche.py            matching, recall/precision/FP, finestre complete
    confronta.py           baseline e report
  models/
    generale/              respiro-en.onnx + manifest + hash
    profili/               profili personali versionati e ripristinabili
  installer/
    payload/               file da installare
    bootstrap/             Program.cs (EXE singolo con ZIP incorporato)
    install.ps1            installa REAPER, Studio o entrambe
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
  `da eliminare/riordino_<data>/legacy_breathclick/` con README di ripristino;
- `da eliminare/` è esclusa dal pacchetto distribuibile e da Git;
- niente file sciolti in radice; ogni cosa ha una casa.

`engine/` non include né REAPER né la GUI: espone un contratto JSON versionato.
`reaper/` traduce il piano in automazioni della DAW; `standalone/` lo traduce in
elaborazione offline e salva solo nuove copie dei file. Le due interfacce non
duplicano il motore AI.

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

### P1 — Motore di editing sicuro, senza AI (in corso)

**La fase più importante.** L'utente segna a mano 10 fiati su 10 spot; il
programma li attenua.

Attività:

- nuovo `reaper/bcnext_core.lua` e `bcnext_edit.lua`;
- risoluzione target (item selezionati → item delle tracce selezionate →
  item sotto cursore solo se unico);
- snapshot item/take/sorgente/posizione/offset/rate con GUID;
- lettura regioni manuali `BCN: fiato` e validazione;
- **confronto take volume envelope vs track volume envelope** con probe reale;
- attenuazione con 4 punti per fiato e fade; **automazioni preesistenti
  rifiutate** (nessun merge in P1, nessun appiattimento);
- **editing incrementale rimandato a P2**: P1 rifiuta nuovi respiri su un item
  gia' attenuato;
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

### P2 — Contratti condivisi, item e asincronia

- formato JSON versionato di eventi e piani di editing, usato da REAPER e
  standalone (`engine/src/protocol`);
- contratto di job asincrono: avanzamento, annullamento, ripresa;
- nuovo `bcnext.exe analyze` con JSON versionato;
- job asincroni in REAPER, cartella privata, polling, timeout, cancellazione;
- mappatura item ritagliati/spostati/take offset; rate e stretch marker;
- multi-item, multi-traccia, spot consecutivi, stesso file condiviso;
- regioni ritagliate ai bordi item;
- diagnostica (versioni, hash, percorso job, ultimo errore).

**Uscita P2:** analisi di una traccia con 5–10 spot senza blocco UI, senza
regioni fuori item, senza toccare altre tracce; contratto JSON approvato e
testato dai due lati; test mock e manuale.

### P3 — Verità e valutazione

- formato verità + validatore;
- strumenti di revisione condivisi (REAPER e, in prospettiva, standalone):
  accetta/rifiuta/aggiungi/finestra completa;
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

### P5 — Profili personali, addestramento e standalone

- ledger correzioni: positivi, negativi espliciti, sconosciuti;
- finestre completamente revisionate;
- trainer C++ del calibratore, gate 6.3;
- profili selezionabili, validati, versionati e ripristinabili;
- **BreathClick Studio**: shell Windows, waveform/spettrogramma, coda batch,
  sessioni di revisione, esportazione, import/export decisioni, gestione
  profili, sezione avanzata per training/diagnostica;
- secondo parlante: riconoscimento utile senza addestramento preliminare.

**Uscita P5:** profilo che migliora una registrazione tenuta fuori senza
peggiorare le altre; standalone utilizzabile per analisi, revisione, batch e
addestramento; nessuna duplicazione del motore.

### P6 — Packaging Windows

- payload, Setup.exe, install.ps1, verify, licenze;
- scelta di installare REAPER, Studio o entrambe;
- test su VM pulita;
- prova di installazione da parte di un utente non tecnico (idealmente un
  collega).

**Uscita P6:** installazione e uso senza strumenti di sviluppo; disinstallazione
pulita; nessuna rete.

### P7 — Riordino definitivo, pulizia e documentazione

- inventario e migrazione in `K:\AI\Auto_Editing\da eliminare\` per data e
  categoria, con hash e README di ripristino;
- archiviazione del vecchio albero (editor, core, cli, reaper_lua) con README;
- README, guida, troubleshooting, test manuale;
- `STATO_PROGETTO.md` aggiornato;
- rimozione di script pericolosi dall'elenco azioni;
- build, test REAPER, test standalone, installer e hash dopo il riordino.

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

Le decisioni 1–6 sono state approvate il 21/10/2026, con le integrazioni
descritte nell'Appendice A. Restano da verificare, non da approvare:

1. **Architettura e ordine P1 → P7**: approvati.
2. **Meccanismo di attenuazione**: take envelope preferito; track envelope come
   ripiego, con protezioni. La scelta definitiva dipende dal probe reale in
   REAPER (in corso).
3. **Editor standalone**: non ritirato; diventa BreathClick Studio. Il VST3
   resta fuori perimetro.
4. **Respiro-en (MIT)** resta il modello generale candidato; il modello 14→1
   viene ritirato dall'uso, non dai dati storici.
5. **Verità a terra**: l'utente produce/conferma le finestre complete; io
   costruisco gli strumenti e propongo i candidati.
6. **Criteri 5.5**: confermati come obiettivo; il numero reale sarà misurato.

---

## 12. Cosa non dichiaro

- Non dichiaro che Respiro-en sia migliore del DSP: i numeri attuali sono
  preliminari e la verità è incompleta.
- Non dichiaro che il take envelope funzioni in REAPER: il probe ha mostrato
  che il chunk con una sola take non ha il blocco `<TAKE`; il parser è stato
  corretto e il probe va rieseguito. La scelta definitiva sarà solo dopo il
  collaudo reale.
- Non dichiaro che il track envelope funzioni in REAPER: il primo tentativo
  via chunk non ha creato l'envelope; è in corso la verifica del formato.
- Non dichiaro che l'installer funzioni su una macchina pulita: non è stato
  provato.
- Non dichiaro raggiunto il 90–95% di recall: oggi, con la verità disponibile,
  la fusione arriva all'80.6% e i falsi positivi non sono misurati.
- Non dichiaro completata nessuna fase finché i test manuali REAPER/Windows
  elencati non sono eseguiti.

---

## Appendice A — Integrazione standalone, apprendimento e riordino

### A.1 Due interfacce, un motore

| Livello | Responsabilità | Non deve fare |
|---|---|---|
| `engine/` | audio, DSP, ONNX, fusione, confini, piani, manifest, JSON versionato | conoscere REAPER, Win32 o la GUI |
| `reaper/` | target item/take, regioni, envelope, undo, job asincroni | contenere DSP o inferenza |
| `standalone/` | shell Windows, waveform, spettrogramma, batch, sessioni, revisione, export | duplicare il riconoscimento |
| `training/` | dataset, calibratore, validazione, export profili | essere necessario all'uso normale |
| `eval/` | verità, metriche, confronti, report | essere distribuito all'utente finale |

Il contratto condiviso è un JSON versionato con:

```json
{
  "schema": 1,
  "job_id": "...",
  "engine_version": "...",
  "model": {"name": "...", "sha256": "..."},
  "audio": {"path": "...", "sha256": "...", "sample_rate": 48000,
            "channels": 1, "frames": 0},
  "events": [
    {"id": "...", "kind": "breath", "start": 0.0, "end": 0.0,
     "confidence": 0.0, "source": "general|dsp|fused|manual"}
  ],
  "plan": {
    "mode": "attenuate|shorten|remove",
    "attenuation_db": -12.0,
    "fade_ms": 15.0,
    "targets": [{"event_id": "...", "start": 0.0, "end": 0.0}]
  }
}
```

REAPER traduce `plan.targets` in automazione della DAW; Studio lo traduce in
una nuova copia WAV (o in una sessione di revisione). Gli stessi intervalli,
parametri e criteri di riconoscimento valgono per entrambe.

### A.2 BreathClick Studio — funzioni

Normali:

- WAV singoli e intere cartelle;
- coda batch con avanzamento, annullamento e ripresa dei lavori interrotti;
- analisi differita, senza tenere l'interfaccia aperta;
- forma d'onda e, opzionale, spettrogramma;
- confidenza per evento, riproduzione, ascolto A/B, salto rapido;
- correzione di inizio/fine, conferma, rifiuto, aggiunta;
- attenuazione naturale / forte / personalizzata;
- elaborazione non distruttiva e export di **nuove copie**;
- sessioni di revisione salvabili e riapribili;
- import/export delle decisioni verso REAPER;
- profili vocali e raccolta annotazioni.

Avanzate (sezione separata):

- valutazione e confronto versioni dei modelli;
- addestramento del calibratore personale;
- diagnostica, log, hash, dataset.

Tecnologia GUI: **Win32 nativo**, per restare senza dipendenze e perché il
repository contiene già waveform e riproduzione collaudati. Il recupero è
valutato in A.4; nessuna seconda applicazione viene scritta durante P1.

### A.3 Apprendimento personale

Stati:

| Stato | Significato | Uso nel training |
|---|---|---|
| positivo | respiro confermato | etichetta 1 |
| negativo | proposta rifiutata o intervallo verificato non-respiro | etichetta 0 |
| sconosciuto | evento non revisionato | **escluso** |
| finestra completa | intervallo in cui l'utente ha controllato tutto | consente i negativi |

Regole:

- mai trasformare uno sconosciuto in negativo;
- il trainer produce un **candidato** profilo, non lo attiva;
- validazione su registrazioni escluse dall'addestramento;
- attivazione solo se supera i criteri (richiamo/F1, precisione, minimo dati);
- versione precedente sempre ripristinabile;
- modello generale sempre disponibile;
- nessun fine-tuning ONNX completo sul PC dell'utente in prima istanza: si
  parte dal calibratore personale; il fine-tuning resta ricerca;
- audio locale, nessun upload automatico.

### A.4 Recupero del vecchio editor Win32

Componenti valutati:

| Componente | Recuperabile | Note |
|---|---|---|
| `PeakCache` + `WaveformView` (disegno, zoom, selezione, regioni, gain curve) | **sì, alto valore** | codice maturo, double buffer, test funzionali; da scollegare da `AudioDocument` |
| `AudioPlayer` (waveOut, blocchi, corsa critica risolta) | **sì** | adatto all'ascolto, non al monitoraggio a bassa latenza |
| `editor_commands.h` | **sì come riferimento** | ID stabili e testati; la nuova shell può riusarne la mappa |
| `editor_window.cpp` (93 KB) | **no, da riscrivere** | accoppiato a vecchio documento, vecchi profili, vecchie regioni; una shell nuova è più chiara |
| Spettrogramma | **da aggiungere** | FFT già disponibile (kissfft) |
| Sessioni di revisione, batch, profili | **da aggiungere** | nuovi, sopra il motore condiviso |

Decisione consigliata: **riusare WaveformView/PeakCache/AudioPlayer**, riscrivere
la shell e il modello di sessione. Se il refactor del vecchio `WaveformView`
dovesse costare più di una riscrittura, la sostituzione va motivata con un
confronto misurato (righe, test, funzioni coperte).

### A.5 Riordino `da eliminare`

- Cartella esatta: `K:\AI\Auto_Editing\da eliminare\`.
- Struttura: `riordino_<AAAA-MM-GG>/<categoria>/`.
- Categorie minime: `build`, `vecchi_progetti`, `documenti_obsoleti`,
  `esperimenti`, `modelli_sostituiti`, `script_pericolosi`.
- Ogni migrazione ha una riga di inventario:
  percorso originale, destinazione, categoria, motivo, SHA-256 quando utile.
- README di ripristino per ogni data.
- Non si cancellano audio, annotazioni, dataset, pesi validi, credenziali o
  progetti REAPER operativi.
- La cartella è esclusa da Git e dal pacchetto distribuibile.
- La migrazione massiva avviene **solo in P7**, dopo il collaudo di REAPER,
  Studio e installer. In P1 si crea solo la cartella e la politica, senza
  spostare materiale operativo.

### A.6 Roadmap aggiornata (sintesi)

| Fase | Contenuto | Interfacce |
|---|---|---|
| P1 | editing REAPER sicuro, take vs track envelope, undo, test | REAPER |
| P2 | contratto JSON condiviso, job asincroni, item/take/rate | motore + REAPER |
| P3 | verità, revisione, metriche, holdout | motore + REAPER + eval |
| P4 | Respiro-en ONNX, fusione, calibrazione generale | motore |
| P5 | profili, training controllato, BreathClick Studio | motore + Studio |
| P6 | installer REAPER/Studio/entrambe, test pulito | distribuzione |
| P7 | `da eliminare`, archiviazione, documentazione finale | tutto |

P1 resta la priorità e non viene rallentata dalla standalone.
