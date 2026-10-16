# BreathClick AI Reducer

**Rimozione automatica di respiri e click dalle tracce vocali.**
Versione 3.0.0 — plugin VST3, estensione REAPER e strumento da riga di comando.

---

## Che cosa fa

Analizza una traccia vocale e individua due tipi di elementi indesiderati:

| Elemento | Come viene individuato | Come viene corretto |
|---|---|---|
| **Respiri** | rumore a banda larga + assenza di voce (salienza armonica) + contesto: un respiro sta in una pausa, una consonante dentro una parola | attenuazione regolabile (default −18 dB) con rampe di attacco e rilascio |
| **Click / pop** | errore di predizione del secondo ordine, picco rispetto alla mediana locale | riparazione per interpolazione, oppure attenuazione |

**Non c'è alcun modello e non c'è alcuna dipendenza esterna.** Tutto il
rilevamento è DSP: FFT, salienza armonica, inviluppo di energia. Il pacchetto non
contiene **nessuna** DLL di terze parti da affiancare, e non esiste un percorso GPU
da scegliere.

---

## Stato della versione 3.0.0

Questa versione è una **riscrittura**, non un aggiornamento incrementale. I difetti
strutturali delle versioni precedenti sono stati rimossi alla radice:

| Problema delle versioni precedenti | Stato in 3.0.0 |
|---|---|
| Inferenza dentro `process()` (thread audio) → glitch, drop-out | **risolto**: thread di analisi dedicato + ring buffer lock-free |
| `std::vector` allocati nel callback audio | **risolto**: tutti i buffer sono preallocati in `setupProcessing` |
| Modello click inesistente (era un Vision Transformer da 343 MB) | **risolto**: rimosso, sostituito da un rilevatore DSP basato sull'errore di predizione |
| Supporto NPU / DirectML mai funzionante | **rimosso** |
| Azioni REAPER registrate con l'API sbagliata → crash | **risolto**: `custom_action_register_t` + `hookcommand2` |
| Unità dei parametri sbagliate nella GUI dell'host ("0.6500 %" invece di "65 %") | **risolto**: conversione corretta in entrambe le direzioni |
| Dipendenza da ONNX Runtime per il gate vocale (13 MB per componente) | **rimosso**: il gate è la salienza armonica, calcolata nel core. Pacchetto da 27,1 MB a 0,4 MB |
| Adattatore LoRA da un repository estraneo, mai collegato a nulla | **rimosso** |
| Codice morto (mel-spettrogramma, model manager, voice profiler, IPC, FFTW) | **spostato in `../da_eliminare/`** |

Verifica automatica: **7 prove su 7 superate**, compreso il **validator ufficiale
Steinberg**.

---

## Requisiti

- Windows 10/11 a 64 bit
- Visual Studio 2022 (Community o Build Tools) con il carico di lavoro C++
- CMake 3.15 o successivo

Tutto qui. Nessuna libreria di terze parti da scaricare: `build.ps1` compila e basta.

---

## Nessuna dipendenza esterna

Il pacchetto non contiene **nessuna** libreria di terze parti: niente
`onnxruntime.dll`, niente cuDNN, niente modelli da affiancare.

Questo è il risultato della rimozione di ONNX Runtime. Fino alla versione
precedente il gate vocale era un modello Silero VAD caricato tramite ONNX: 2,3 MB
di modello per 13 MB di runtime, replicato accanto a **ogni** componente — CLI,
editor, plugin, estensione. Quattro copie, 52 MB, per rispondere a una domanda
("qui c'è voce?") a cui la salienza armonica già risponde.

Il gate vocale ora è calcolato nel core, per ogni frame, insieme alle altre
feature spettrali. Il pacchetto è passato da **27,1 MB a 0,4 MB**.

**Perché era stato scelto ONNX.** Il progetto aveva un percorso GPU completo, con
CUDA 12.8 e cuDNN 9. Era stato misurato, e la GPU risultava **circa tre volte più
lenta della CPU**: su 96 secondi di audio, 0,527 s di solo DSP contro 2,665 s
con il gate su CUDA. Il costo per chiamata del trasferimento verso il dispositivo
dominava su un modello da 2,3 MB che lavora su finestre da 32 ms.

Togliere il modello risolve entrambi i problemi insieme: niente GPU da scegliere,
niente DLL da caricare, e niente che possa funzionare su una macchina e non su
un'altra.
## Compilazione

```powershell
cd AI_BreathClick
.\build.ps1 -Test -Install
```

Lo script individua da solo compilatore e CMake, compila tutto ed esegue le
prove. Altre opzioni:

```powershell
.\build.ps1                 # solo compilazione
.\build.ps1 -Clean          # ricompila da zero
.\build.ps1 -Test -Install  # compila, verifica e installa per REAPER
.\build.ps1 -Package        # produce lo ZIP di distribuzione

.\build.ps1 -Config Debug   # compilazione Debug
```

### Compilazione manuale

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

---

## Installazione

```powershell
.\build.ps1 -Package
```

Produce `build\package\BreathClick-3.0.0-win64.zip` (circa 27 MB) con dentro
tutto: editor, CLI, plugin VST3, estensione REAPER, documentazione e note di
licenza. Il pacchetto include anche `install.ps1`, che installa ogni componente
nella posizione giusta:

```powershell
.\install.ps1               # installa tutto (non serve l'amministratore)
.\install.ps1 -Uninstall    # rimuove tutto
.\install.ps1 -DryRun       # mostra cosa farebbe
.\install.ps1 -ReaperOnly   # solo l'estensione REAPER
```

L'installazione mette:

| Componente | Dove |
|---|---|
| Editor e CLI | `%LOCALAPPDATA%\Programs\BreathClick` |
| Plugin VST3 | `C:\Program Files\Common Files\VST3` (o la cartella utente, se non è scrivibile) |
| Estensione REAPER | `%APPDATA%\REAPER\UserPlugins` |

Aggiunge le scorciatoie nel menu Start e una voce in *App e funzionalità* con il
disinstallatore. Se la cartella VST3 di sistema non è scrivibile senza
amministratore, l'installer usa quella utente e **lo dice**, invece di chiedere
l'elevazione a sorpresa o fallire.

Il pacchetto viene controllato durante la costruzione: se manca una dipendenza
componente la creazione **fallisce** e l'elenco di cosa manca viene
**fallisce** e l'elenco di cosa manca viene stampato. Un pacchetto incompleto si
scoprirebbe altrimenti solo a installazione fatta.

---
## Verifica del rilevamento

```powershell
.\build\bin\Release\bc_cli.exe selftest
```

```
  Respiri attesi    : 3  trovati: 3  mancati: 0  falsi positivi: 0
  Click attesi      : 4  trovati: 4  mancati: 0  falsi positivi: 0
  Richiamo respiri  : 100 %
  Richiamo click    : 100 %
  ESITO             : SUPERATO
```

Esegue il rilevamento su un segnale generato con eventi di posizione nota e
confronta il risultato con la verita' a terra. E' il modo piu' rapido per sapere
se il motore funziona, senza ascoltare nulla.

**Non c'e' un dispositivo da scegliere**: non esiste un percorso GPU, ne' un
modello da caricare. Tutto il rilevamento e' DSP e gira su CPU.


## Documentazione

| Documento | Contenuto |
|---|---|
| [INSTALLAZIONE.md](docs/INSTALLAZIONE.md) | Installazione, verifica e primo avvio di ogni strumento |
| [GUIDA_USO.md](docs/GUIDA_USO.md) | Uso dettagliato dei quattro strumenti |
| [ARCHITETTURA.md](docs/ARCHITETTURA.md) | Come è fatto dentro e perché |
| [TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | Problemi e soluzioni |
| [GITHUB.md](docs/GITHUB.md) | Pubblicazione del repository e questioni di licenza |

---

## I quattro modi di usarlo

### 1. Editor waveform (lavoro manuale sul file)

```powershell
.\build\bin\Release\bc_editor.exe take.wav
```

Un editor leggero per il singolo file: forma d'onda con zoom, le regioni
rilevate disegnate sopra, tagli, fade, guadagno per regione e generale,
annulla/ripristina illimitato e **riproduzione audio** per sentire il risultato
mentre si lavora.

Il file originale **non viene mai modificato**: regioni, fade e guadagno sono
elementi non distruttivi, e anche i tagli sono annullabili.

| Comando | Scorciatoia |
|---|---|
| Apri / Salva con nome | `Ctrl+O` / `Ctrl+S` |
| Analizza | `Ctrl+R` |
| Riproduci / ferma | `Spazio` |
| Annulla / ripristina | `Ctrl+Z` / `Ctrl+Y` |
| Elimina la selezione chiudendo il buco | `Canc` |
| Silenzia / ritaglia sulla selezione | menu Modifica |
| Seleziona tutto / deseleziona | `Ctrl+A` / `Esc` |
| Ingrandisci / riduci | `Ctrl+rotella`, `+` / `-` |
| Scorri | rotella |
| Riproduci da un punto | doppio clic |

Trascinando si modificano le cose: sul bordo di una regione se ne sposta il
confine, dentro una regione la si sposta intera, su area vuota si crea una
selezione, sul righello si sposta la testina. Il tasto destro apre il menu della
regione.

### 2. Strumento da riga di comando (analisi offline, qualità massima)

```powershell
cd build\bin\Release

bc_cli gen-test prova.wav            # genera un WAV di prova con eventi noti
bc_cli gen-test prova.wav            # genera un WAV di prova con eventi noti
bc_cli analyze take.wav              # elenca respiri e click
bc_cli process take.wav pulito.wav   # crea la versione corretta
bc_cli selftest                      # verifica il rilevamento su segnale noto
```

### 3. Plugin VST3 (in tempo reale, dentro il DAW)

Il bundle è in `build\dist\VST3\BreathClickVST3.vst3`. Copiarlo in
`C:\Program Files\Common Files\VST3\` e riavviare il DAW.

Il plugin attenua respiri e click mentre l'audio passa. **Non** ripara i click in
tempo reale: per la riparazione serve guardare avanti nel segnale, cosa che un
plugin in tempo reale non può fare. Per la riparazione usare la CLI o l'estensione REAPER.

### 4. Estensione REAPER (flusso di lavoro sul progetto)

L'unità di lavoro è la **traccia**, non il singolo item: una voce è quasi sempre
composta da più item (comping, punch-in) e lavorare su un solo item lascerebbe
fuori la maggior parte del materiale. Tutte le azioni analizzano e modificano
**l'intera traccia selezionata**.

`build\dist\REAPER\UserPlugins\` contiene la DLL e le sue dipendenze. Copiare
**tutto il contenuto** in `%APPDATA%\REAPER\UserPlugins\` e riavviare REAPER.

Le azioni si trovano nella lista azioni cercando `BreathClick`:

| Azione | Effetto |
|---|---|
| analizza la traccia selezionata | legge tutti gli item e riporta il riepilogo nella console |
| analizza la traccia e crea le regioni | analizza e crea le regioni nel progetto |
| crea regioni dai rilevamenti | usa l'ultima analisi |
| **dividi gli item sulle regioni** | taglia **tutti** gli item della traccia sui confini delle regioni, così ogni respiro diventa un oggetto spostabile |
| **scrivi le attenuazioni come envelope di volume** | scrive le attenuazioni sulla traccia come envelope, senza toccare l'audio |
| applica la correzione alla traccia | rende un file corretto per **ogni** item e ne sostituisce la sorgente (un solo `Ctrl+Z` annulla tutto) |
| esporta il report CSV | `*_breathclick.csv` accanto al progetto |
| cancella le regioni BreathClick | rimuove solo le proprie regioni |
| vai alla regione successiva / precedente | navigazione |
| mostra il dispositivo di calcolo | verifica quale percorso di calcolo è attivo e perché |
| mostra le statistiche dell'ultima analisi | riepilogo |

Le posizioni dei rilevamenti sono in **tempo di progetto**, quindi regioni,
envelope e tagli si allineano direttamente alla timeline.

> L'envelope di volume viene scritto anche se la corsia non è visibile, perché è
> un envelope interno che esiste su ogni traccia. Se la corsia non è mostrata
> l'estensione lo segnala. In **Trim/Read REAPER ignora l'envelope**: se la
> traccia è in quel modo, l'estensione passa a **Read** — e lo fa dentro il
> blocco di undo, così `Ctrl+Z` ripristina anche il modo.

---

## Come funziona il rilevamento

### Click: errore di predizione

Un click è un campione che il resto del segnale non riesce a predire. Si calcola
l'errore di un predittore del secondo ordine:

```
d[n] = x[n] − (x[n−1] + x[n+1]) / 2
```

Per un segnale a banda limitata — la voce — `d[n]` è minuscolo. Per un impulso
`d[n]` è grande quanto l'impulso. Il rapporto fra il picco di `|d|` nella
sotto-finestra (1.33 ms) e la **mediana** di `|d|` sulla storia recente è una
misura di impulsività indipendente dal livello.

I valori misurati separano i fenomeni in modo netto:

| Segnale | rapporto picco/mediana |
|---|---|
| click reale | 1000 – 1400 |
| attacco di un respiro | 20 – 95 |
| voce | 6 – 11 |

La soglia (25–120) sta quindi in una zona di separazione molto ampia. A questa si
aggiunge un controllo di **larghezza**: un click interessa 1–3 campioni, un attacco
di nota ha una salita larga.

### Respiri: rumore a banda larga senza voce

**Tre soglie esplicite**, ognuna su una grandezza misurabile:

1. **rumore a banda larga** — flatness spettrale ≥ 0,11 (respiro 0,15–0,21, voce 0,02–0,03);
2. **assenza di voce** — salienza armonica ≤ 0,55 (respiro 0,30–0,50, voce 0,90–1,00);
3. **udibile** — livello ≥ −50 dB.

Il punteggio riportato è **il margine della condizione più debole**: un "e" vale
quanto la sua condizione peggiore. Così `punteggio > 0` significa esattamente
"tutte e tre passano", e il valore dice anche quale delle tre è il collo di
bottiglia.

Le tre soglie sono misurabili con `bc_cli analyze take.wav --dump-scores punteggi.csv`,
che stampa flatness, armonicità e livello per ogni frame. Si correggono guardando i
numeri, non indovinando.

**Il contesto, non il suono.** Un respiro e una esse sono lo stesso suono: rumore
a banda larga, non armonico. Flatness e armonicità dei due si sovrappongono
(0,308 contro 0,332; 0,430 contro 0,408) e nessuna soglia su quelle li separa.
Quello che separa è **il livello di ciò che sta attorno**: un respiro non è molto
più piano di chi lo circonda, una consonante sta in mezzo a parlato forte.

Misurato su 13 take reali: precisione dell'**84%** sul contesto, 80 respiri
trovati in 22,4 minuti. Il rilevatore **propone**, l'orecchio decide.

---

## Struttura del progetto

```
AI_BreathClick/
├─ core/            motore condiviso (DSP, analisi, editing, documento, I/O)
├─ cli/             strumento bc_cli
├─ editor/          editor waveform standalone (bc_editor)
├─ vst3/            plugin VST3 (processore, controller, GUI, motore di analisi)
├─ reaper_ext/      estensione REAPER
├─ tools/           diagnostica (bc_plugin_check)
├─ tests/           prove automatiche
├─ shared/          generatore di segnali sintetici con verità a terra
├─ docs/            documentazione
├─ third_party/     kissfft, SDK VST3 e REAPER (nessun runtime di inferenza)
└─ build.ps1        compilazione
```

Documentazione di dettaglio:

- [`docs/ARCHITETTURA.md`](docs/ARCHITETTURA.md) — com'è fatto il codice e perché
- [`docs/GUIDA_USO.md`](docs/GUIDA_USO.md) — uso pratico dei tre strumenti
- [`docs/TROUBLESHOOTING.md`](docs/TROUBLESHOOTING.md) — problemi e soluzioni

---

## Verifica

```powershell
.\build.ps1 -Test
```

| Prova | Cosa verifica |
|---|---|
| `bc_tests` | feature, ricampionatore, rilevatori, analisi con verità a terra, correzione, WAV, politica del dispositivo |
| `bc_document_tests` | modello del documento: regioni, tagli, fade, rendering e soprattutto il **ritorno esatto** dopo annullamento, campione per campione |
| `bc_cli_selftest` | richiamo e falsi positivi su materiale sintetico, silenzio, solo voce, round-trip WAV, riduzione di energia |
| `editor_smoke` | l'editor viene davvero avviato su un file reale: deve restare vivo con la finestra aperta e chiudersi pulito |
| `vst3_plugin_check` | il plugin si carica, espone le classi giuste ed elabora 200 blocchi reali |
| `vst3_bundle_install` | il bundle si installa nella struttura corretta |
| `vst3_validator` | **validator ufficiale Steinberg**: 47 controlli, 0 errori |

### Cosa le prove *non* coprono

Due limiti dichiarati, perché un limite nascosto è peggio di un limite noto:

- **L'estensione REAPER non è mai stata eseguita dentro REAPER.** È verificata
  per compilazione, link e registrazione delle azioni, ma le azioni non sono
  state provate su un progetto reale.
- **L'interazione con il mouse nell'editor non è coperta da test automatici.**
  La prova `editor_smoke` verifica che l'editor si avvii, apra un file e regga,
  ma trascinare i bordi delle regioni, i tagli e i fade vanno verificati a mano.
  Il modello sottostante (tagli, regioni, annullamento, rendering) è invece
  coperto in modo esaustivo da `bc_document_tests`.