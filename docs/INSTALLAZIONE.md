# Installazione e primo avvio

Questa è la guida pratica: cosa contiene il pacchetto, come si installa, come si
verifica che funzioni e cosa fare la prima volta con ciascuno dei quattro
strumenti.

---

## Cosa contiene

Un solo motore di analisi, usato da quattro strumenti. Si installano tutti
insieme, ma si possono usare separatamente.

| Strumento | A cosa serve | Quando usarlo |
|---|---|---|
| **Editor** | Lavoro manuale su un singolo file, con ascolto | Quando vuoi vedere cosa è stato rilevato e ritoccarlo |
| **CLI** | Elaborazione da riga di comando | Per automatizzare, o per un file singolo senza aprire nulla |
| **Plugin VST3** | Dentro il DAW, in tempo reale | Quando vuoi sentire l'effetto mentre il progetto suona |
| **Estensione REAPER** | Sul progetto, a livello di traccia | Quando lavori in REAPER e vuoi regioni, envelope e tagli |

Solo CLI, editor ed estensione REAPER possono **riparare** i click. Il plugin,
lavorando in tempo reale, può solo attenuarli: la riparazione richiede di
guardare avanti nel segnale.

---

## Requisiti

- Windows 10 o 11, a 64 bit
- Nient'altro

**Nessuna libreria di terze parti da scaricare.** Il pacchetto non contiene
`onnxruntime.dll`, modelli o runtime: tutto il rilevamento è DSP e compilato
dentro i binari.

---

## Installazione automatica (consigliata)

Estrai lo ZIP dove preferisci, apri PowerShell in quella cartella ed esegui:

```powershell
.\install.ps1
```

Non serve l'amministratore.

Se Windows blocca lo script perché "non firmato", esegui una volta:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\install.ps1
```

Questo vale solo per quella finestra di PowerShell e non cambia le impostazioni
del sistema.

### Cosa fa esattamente

| Componente | Dove lo mette |
|---|---|
| Editor e CLI | `%LOCALAPPDATA%\Programs\BreathClick\` |
| Plugin VST3 | `C:\Program Files\Common Files\VST3\` |
| Estensione REAPER | `%APPDATA%\REAPER\UserPlugins\` |

In più:

- aggiunge le scorciatoie **BreathClick Editor** e **Documentazione** al menu Start
- aggiunge una voce in *App e funzionalità*, con il disinstallatore
- **alla fine esegue da solo la verifica** e ti dice cosa fare

Se la cartella VST3 di sistema non è scrivibile senza amministratore, l'installer
usa la cartella utente (`%LOCALAPPDATA%\Programs\Common\VST3`) e **te lo dice**,
invece di chiedere l'elevazione a sorpresa o fallire in silenzio. In quel caso
dovrai aggiungere quel percorso fra le cartelle VST del tuo DAW.

### Altre opzioni

```powershell
.\install.ps1 -DryRun          # mostra cosa farebbe, senza toccare nulla
.\install.ps1 -ReaperOnly      # solo l'estensione REAPER
.\install.ps1 -NoVst3          # senza il plugin VST3
.\install.ps1 -NoReaper        # senza l'estensione REAPER
.\install.ps1 -NoShortcuts     # senza scorciatoie e voce in App e funzionalità
.\install.ps1 -Quick           # salta la verifica finale
```

---

## Verifica

```powershell
.\verify.ps1
```

Non si limita a controllare che i file esistano: **esegue davvero il motore**
(autoprova su un segnale sintetico di cui conosce la risposta attesa), **avvia
l'editor**, e controlla dove sono finiti plugin ed estensione — compreso se
mancano le dipendenze.

L'output ti dice cosa fare in base a quello che trova:

```
Motore di elaborazione
  [ OK ] bc_cli.exe trovato
  [ OK ] dispositivo di calcolo: CPU
  [ OK ] autoprova superata - Respiri attesi: 3  trovati: 3  mancati: 0

Editor
  [ OK ] bc_editor.exe trovato
  [ OK ] l'editor si avvia e la finestra resta aperta

Plugin VST3
  [ OK ] installato e completo in C:\Program Files\Common Files\VST3

Estensione REAPER
  [ OK ] REAPER trovato
  [ OK ] estensione completa in UserPlugins
  [  !  ] REAPER e' in esecuzione: l'estensione si carica solo all'avvio
```

Con `-Quick` salta le prove che avviano programmi.

---

## Primo avvio, strumento per strumento

### Editor

```powershell
& "$env:LOCALAPPDATA\Programs\BreathClick\editor\bc_editor.exe" take.wav
```

Oppure dal menu Start: **BreathClick Editor**.

1. **Apri** il file (`Ctrl+O`) — o passalo come argomento
2. **Analizza** (`Ctrl+R`): le regioni compaiono sopra la forma d'onda, gialle i
   respiri e rosse i click
3. **Ascolta** (`Spazio`): si sente esattamente quello che verrà esportato
4. **Ritocca**: trascina i bordi delle regioni, elimina quelle sbagliate,
   aggiungine dove serve
5. **Salva con nome** (`Ctrl+S`) o **Esporta** (`Ctrl+E`)

Il file originale non viene mai modificato: regioni, fade e guadagno sono
elementi non distruttivi, e anche i tagli sono annullabili.

| Comando | Scorciatoia |
|---|---|
| Apri / Salva con nome | `Ctrl+O` / `Ctrl+S` |
| Analizza | `Ctrl+R` |
| Riproduci / ferma | `Spazio` |
| Annulla / ripristina | `Ctrl+Z` / `Ctrl+Y` |
| Elimina la selezione chiudendo il buco | `Canc` |
| Ingrandisci / riduci | `Ctrl+rotella`, `+` / `-` |
| Scorri | rotella |
| Riproduci da un punto | doppio clic |

### CLI

```powershell
cd "$env:LOCALAPPDATA\Programs\BreathClick\cli"

.\bc_cli.exe analyze take.wav             # analizza e mostra cosa ha trovato
.\bc_cli.exe process take.wav -o pulito.wav   # elabora e salva
.\bc_cli.exe --help                       # elenco completo
```

### Plugin VST3

1. Apri il DAW e **rifai la scansione dei plugin VST3**
2. Cerca **BreathClick** fra gli effetti
3. Inseriscilo sulla traccia vocale

In tempo reale attenua respiri e click. Non ripara i click: per quello servono
l'editor, la CLI o l'estensione REAPER, che possono guardare avanti nel segnale.

### Estensione REAPER

1. **Chiudi REAPER**, poi riaprilo — l'estensione si carica solo all'avvio
2. Apri la **lista azioni** (menu `?` → *Show action list*)
3. Cerca `BreathClick`: compaiono **12 azioni**

| Azione | Cosa fa |
|---|---|
| analizza la traccia selezionata | legge tutti gli item e riporta il riepilogo |
| analizza la traccia e crea le regioni | analizza e crea le regioni nel progetto |
| crea regioni dai rilevamenti | usa l'ultima analisi |
| **dividi gli item sulle regioni** | taglia tutti gli item sui confini, così ogni respiro diventa spostabile |
| **scrivi le attenuazioni come envelope di volume** | attenuazioni sulla traccia, senza toccare l'audio |
| applica la correzione alla traccia | scrive un file corretto per ogni item (un `Ctrl+Z` annulla tutto) |
| esporta il report CSV | accanto al progetto |
| cancella le regioni BreathClick | rimuove solo le proprie regioni |
| vai alla regione successiva / precedente | navigazione |
| mostra il dispositivo di calcolo | quale percorso di calcolo è attivo |
| mostra le statistiche dell'ultima analisi | riepilogo |

**L'unità di lavoro è la traccia, non l'item.** Seleziona una traccia (basta
selezionare un item della traccia) e l'analisi copre tutti i suoi item. Una voce
è quasi sempre composta da più item — comping, punch-in — e lavorare su un solo
item lascerebbe fuori il resto.

Due percorsi possibili, a seconda di cosa vuoi:

- **Non distruttivo** → *scrivi le attenuazioni come envelope*. L'audio non viene
  toccato; si può modificare o disfare in qualsiasi momento.
- **Consegna** → *applica la correzione*. Scrive nuovi file WAV per ogni item e
  ne sostituisce la sorgente. Gli originali restano intatti.

> In **Trim/Read REAPER ignora l'envelope di volume**: i punti ci sarebbero ma
> non si sentirebbero. Se la traccia è in quel modo, l'estensione passa a
> **Read** — e lo fa dentro il blocco di annullamento, così `Ctrl+Z` ripristina
> anche il modo.

---

## Installazione manuale

Se preferisci non usare lo script, i file sono già disposti per la copia a mano.

**Editor e CLI** — si possono usare da dove sono, senza installare nulla:

```
editor\bc_editor.exe
cli\bc_cli.exe
```

**Plugin VST3** — copia la cartella intera:

```
vst3\BreathClickVST3.vst3   ->   C:\Program Files\Common Files\VST3\
```

**Estensione REAPER** — copia **tutto il contenuto**, non solo la DLL:

```
reaper\UserPlugins\*   ->   %APPDATA%\REAPER\UserPlugins\
```

Basta un file:

```
reaper_breathclick.dll
```

L'estensione non ha dipendenze esterne. Prima ne servivano tre, e se mancava una
dipendenza Windows rifiutava di caricare la DLL.

> **Nota.** Il caricamento dell'estensione e' **silenzioso**: non compare
> nessun messaggio in console, ed e' voluto. Per sapere se e' caricata, cerca
> `BreathClick` nella lista azioni: se le 12 azioni ci sono, c'e'.

---

## Disinstallazione

```powershell
.\install.ps1 -Uninstall
```

Oppure da *Impostazioni → App → App e funzionalità* → **BreathClick AI Reducer**.

Rimuove i programmi, il plugin, l'estensione, le scorciatoie e la voce di
registro. **Non tocca** i tuoi file audio né i file corretti che hai prodotto.

---

## Se qualcosa non funziona

Esegui prima `.\verify.ps1`: dice qual è il problema esatto.

| Sintomo | Causa probabile |
|---|---|
| REAPER non mostra le azioni BreathClick | manca `onnxruntime.dll` in UserPlugins, oppure REAPER non è stato riavviato |
| Il plugin non compare nel DAW | il bundle è incompleto, oppure il DAW non ha rifatto la scansione |
| L'editor non si apre | reinstallare: il pacchetto è incompleto |
| "esecuzione di script disabilitata" | `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass` |

La guida completa ai problemi è in `docs\TROUBLESHOOTING.md`.

---

## Nessuna dipendenza esterna

Il pacchetto non contiene **nessuna** libreria di terze parti. Niente
`onnxruntime.dll`, niente cuDNN, niente modelli da affiancare.

Fino alla versione precedente il gate vocale era un modello Silero VAD caricato
tramite ONNX Runtime: 2,3 MB di modello per 13 MB di runtime, replicato accanto a
**ogni** componente — CLI, editor, plugin, estensione. Quattro copie, 52 MB, per
rispondere a una domanda ("qui c'è voce?") a cui la salienza armonica già
rispondeva, calcolata nel core per ogni frame.

Il pacchetto è passato da **27,1 MB a 0,4 MB**, e l'estensione REAPER da 15,2 MB a
**181 KB**.

**Perché ONNX era stato scelto.** Per la GPU. Il percorso CUDA era completo e
funzionante, ma misurato: su 96 secondi di audio la stessa analisi richiedeva
0,527 s di solo DSP contro 2,665 s con il gate su CUDA. Il costo per chiamata del
trasferimento verso il dispositivo dominava su un modello da 2,3 MB che lavora su
finestre da 32 ms.

Togliendo il modello spariscono insieme la GPU, la scelta del dispositivo e la
possibilità che una macchina si comporti diversamente da un'altra.
