# Guida all'uso

Uso pratico dei tre strumenti. Tutti gli esempi partono da
`K:\AI\Auto_Editing\AI_BreathClick`.

---

## Quale strumento usare

| Situazione | Strumento |
|---|---|
| Voglio vedere cosa è stato rilevato e ritoccarlo a mano | **Editor** |
| Devo ascoltare il risultato mentre lo costruisco | **Editor** |
| Devo pulire un file senza aprire altro | **Editor** o **CLI** |
| Sto lavorando in REAPER sul progetto | **Estensione REAPER** |
| Voglio sentire l'effetto mentre il DAW suona | **Plugin VST3** |
| Devo capire se il rilevatore sta funzionando | **CLI** (`bc_cli selftest`) |

Solo CLI, editor ed estensione REAPER possono **riparare** i click. Il plugin,
lavorando in tempo reale, può solo attenuarli.

---

## 0. Editor waveform

```powershell
cd build\bin\Release
.\bc_editor.exe                    # si apre vuoto
.\bc_editor.exe take.wav           # apre subito un file
```

### Il giro di lavoro tipico

1. **Apri** il file (`Ctrl+O`).
2. **Analizza** (`Ctrl+R`): le regioni compaiono colorate sopra la forma d'onda —
   gialle i respiri, rosse i click.
3. **Ascolta** (`Spazio`). La riproduzione passa dal documento *reso*, quindi si
   sente esattamente quello che verrà esportato.
4. **Ritocca**: trascina i bordi delle regioni, elimina quelle sbagliate, aggiungine
   dove serve, regola l'attenuazione di ognuna.
5. **Taglia** dove c'è rumore o silenzio di troppo: seleziona e premi `Canc`
   (il buco viene chiuso) oppure *Silenzia* / *Ritaglia* dal menu Modifica.
6. **Salva con nome** o **Esporta**: viene scritto il risultato, non l'originale.

### La forma d'onda

- **Curva verde in alto**: è il guadagno che verrà applicato. Guadagno 1.0 al
  bordo superiore, 0.0 in fondo, quindi un'attenuazione si vede come un
  avvallamento. Viene disegnata dalla stessa funzione che applica il guadagno:
  non possono divergere.
- **Regioni gialle** = respiri, **rosse** = click. Con un bordo grigio se
  disattivate. Le regioni strette che non hanno spazio per un'etichetta restano
  comunque visibili.
- **Barra gialla verticale** = testina di riproduzione.

### Il mouse

| Dove | Cosa fa |
|---|---|
| sul righello dei tempi | sposta la testina |
| sul bordo di una regione | ne sposta il confine |
| dentro una regione | la sposta intera |
| su area vuota | crea una selezione |
| doppio clic | riproduce da quel punto |
| tasto destro | menu della regione |
| rotella | scorre |
| `Ctrl` + rotella | ingrandisce o riduce |

### Il menu Regione

Con una regione selezionata si può: eliminarla, attivarla o disattivarla,
cambiare tipo (respiro ↔ click), decidere se **riparare** un click per
interpolazione invece di attenuarlo, e regolare l'attenuazione a passi di 3 dB.

Cambiando tipo, il trattamento predefinito segue: un click si ripara, un respiro
si attenua.

### Cosa è annullabile

Tutto. La cronologia conserva i campioni effettivamente rimossi e la loro
posizione, non una copia dell'intero file a ogni passo: si possono accumulare
centinaia di operazioni su un brano lungo senza esaurire la memoria. Oltre
512 MB di cronologia i passi più vecchi vengono scartati.

**Le regioni seguono i cambi di lunghezza.** Se tagli un pezzo prima di una
regione, quella regione scorre indietro; se una regione cade dentro il taglio
sparisce; se lo attraversa viene accorciata. È il comportamento che ci si
aspetta e vale anche per gli annullamenti.

### Limiti dichiarati

- **Non c'è una timeline a più tracce.** L'editor lavora su un file per volta.
  Per spostare oggetti su una timeline vera si usa l'estensione REAPER, che
  divide gli item sulle regioni e li rende spostabili.
- **La forma d'onda è combinata**: con più canali si vedono due corsie (i primi
  due canali), non tutti.

---

## 1. CLI

I file prodotti si trovano in `build\bin\Release`. Conviene spostarsi lì, perché
`bc_cli` non cerca nessun modello: il gate vocale è calcolato nel motore, per ogni frame.

```powershell
cd build\bin\Release
```

### Verificare il dispositivo

```powershell
.\bc_cli.exe selftest
```

```powershell
.\bc_cli.exe selftest
```

```
Selftest del rilevamento
========================

  Respiri attesi    : 3  trovati: 3  mancati: 0  falsi positivi: 0
  Click attesi      : 4  trovati: 4  mancati: 0  falsi positivi: 0
  Richiamo respiri  : 100 %
  Richiamo click    : 100 %
```

Esegue il rilevamento su un segnale generato con eventi di posizione nota e
confronta il risultato con la verita' a terra. E' il modo piu' rapido per sapere
se il motore funziona, senza dover ascoltare nulla.

**Non c'e' un dispositivo da scegliere.** Il rilevamento e' tutto DSP e gira su
CPU: non esiste un percorso GPU, ne' un modello da caricare.
### Analizzare una traccia

```powershell
.\bc_cli.exe analyze take.wav
```

```
File             : take.wav
Canali           : 1
Sample rate      : 48000 Hz
Durata           : 6.400 s
Gate vocale      : salienza armonica (nessun modello)
Finestre         : 1196
Fondo rumore     : -77.0 dB
Tempo analisi    : 0.691 s  (9.3x realtime)

RILEVAMENTI
   #  Tipo      Inizio        Fine          Durata    Confidenza
  --- --------- ------------- ------------- --------- ----------
    1 Click     00:01.090     00:01.098          8 ms      1.00
    2 Click     00:01.707     00:01.714          7 ms      1.00
    3 Respiro   00:01.872     00:02.078        206 ms      1.00
    ...
```

Esportazioni:

```powershell
.\bc_cli.exe analyze take.wav --csv report.csv      # tabella dei rilevamenti
.\bc_cli.exe analyze take.wav --json report.json    # stesso contenuto in JSON
.\bc_cli.exe analyze take.wav --dump-scores s.csv   # punteggi per frame (taratura)
```

Il CSV dei punteggi contiene, per ogni frame dei respiri, anche **armonicità,
flatness e livello**: sono le grandezze su cui si regolano le soglie, ed è utile
guardarle quando un rilevamento non torna.

### Correggere una traccia

```powershell
.\bc_cli.exe process take.wav take_pulito.wav
```

| Opzione | Effetto | Default |
|---|---|---|
| `--breath-reduction <dB>` | quanto attenuare i respiri | `-18` |
| `--click-reduction <dB>` | quanto attenuare i click non riparabili | `-60` |
| `--no-repair` | non riparare i click per interpolazione | riparazione attiva |
| `--format pcm16\|pcm24\|float32` | formato di uscita | `pcm24` |
| `--mode breath\|click\|both` | cosa cercare | `both` |

### Regolare la sensibilità

```powershell
.\bc_cli.exe analyze take.wav --sensitivity 0.7          # più sensibile
.\bc_cli.exe analyze take.wav --breath-threshold 0.65    # più selettivo sui respiri
.\bc_cli.exe analyze take.wav --mode breath            # solo respiri, senza click
```

`--mode` limita il rilevamento a un solo tipo di evento: utile per concentrarsi
sui respiri senza che i click sporchino il report.

### Generare materiale di prova

```powershell
.\bc_cli.exe gen-test prova.wav
```

Crea 6,4 s di voce sintetica con **3 respiri e 4 click in posizioni note**
(1.093, 1.710, 2.753, 5.310 s per i click). Serve a verificare che il rilevamento
funzioni e a misurare l'effetto delle modifiche alle soglie.

### Verificare tutto

```powershell
.\bc_cli.exe selftest
```

Esegue cinque prove (richiamo e falsi positivi, silenzio, solo voce, round-trip WAV,
riduzione di energia) ed esce con codice diverso da zero se qualcosa fallisce.

---

## 2. Plugin VST3

### Installazione

```powershell
.\build.ps1 -Install
Copy-Item build\dist\VST3\BreathClickVST3.vst3 "C:\Program Files\Common Files\VST3\" -Recurse -Force
```

Riavviare il DAW. Il plugin compare come **BreathClick AI Reducer**.

> Il bundle non contiene dipendenze esterne: nessuna DLL da affiancare, nessun
> modello da copiare. Sono pochi megabyte in tutto.
### Uso

Inserire il plugin **come primo effetto** nella catena della traccia vocale.

1. Mettere in play e guardare le due spie: **RESPIRO** e **CLICK** si accendono
   quando il rilevatore scatta.
2. Regolare **Soglia respiri** finché le spie si accendono sui respiri e non sulla voce.
3. Regolare **Riduzione respiri** in base a quanto si vuole attenuare.
4. **Attacco** e **Rilascio** controllano quanto la riduzione è graduale: un rilascio
   troppo corto si sente come un "buco".

### Parametri

| Parametro | Intervallo | Default | Note |
|---|---|---|---|
| Bypass | attivo/escluso | escluso | esclude l'elaborazione ma **non** l'analisi |
| Correzione attiva | sì/no | sì | interruttore principale |
| Modalità | Respiri / Click / entrambi | entrambi | |
| Soglia respiri | 0–100 % | 55 % | |
| Soglia click | 0–100 % | 55 % | |
| Riduzione respiri | 0…−30 dB | −18 dB | |
| Riduzione click | 0…−30 dB | −30 dB | |
| Sensibilità respiri / click | 0–100 % | 50 % | sposta le soglie del rilevatore |
| Attacco | 1–50 ms | 8 ms | |
| Rilascio | 20–500 ms | 82 ms | |
| Durata minima respiro | 30–300 ms | 90 ms | sotto questa soglia si ignorano |
| Durata minima click | 1–20 ms | 2 ms | |
| Dispositivo | — (non esiste più: tutto su CPU) | — |

**Bypass non ferma l'analisi.** È voluto: se l'analisi si fermasse, al momento di
riattivare la correzione servirebbero centinaia di millisecondi prima che il
rilevatore torni operativo.

---

## 3. Estensione REAPER

### Installazione

```powershell
.\build.ps1 -Install
Copy-Item build\dist\REAPER\UserPlugins\* "$env:APPDATA\REAPER\UserPlugins\" -Recurse -Force
```

Riavviare REAPER. Copiare **tutto**, non solo la DLL: le dipendenze e la cartella
`models\` devono stare accanto ad essa.

### Le azioni

Aprire la lista azioni (`?`) e cercare `BreathClick`:

| Azione | Quando usarla |
|---|---|
| **analizza e crea le regioni** | il flusso normale: si vedono subito le regioni nel progetto |
| analizza il take selezionato | solo per sapere che cosa c'è, senza creare nulla |
| crea regioni dai rilevamenti | dopo aver cambiato idea sui parametri |
| **applica la correzione al take** | produce il file corretto e lo mette al posto del take |
| esporta il report CSV | per tenere traccia o per analisi esterne |
| cancella le regioni BreathClick | rimuove **solo** le proprie regioni, non i marker dell'utente |
| vai alla regione successiva / precedente | per rivedere i punti uno per uno |
| mostra lo stato del gate vocale | verifica che il rilevamento sia attivo |
| mostra le statistiche dell'ultima analisi | riepilogo numerico |

Assegnare una scorciatoia alle azioni usate più spesso (pulsante destro →
*Add shortcut*).

### Flusso di lavoro consigliato

1. Selezionare l'item vocale.
2. **analizza e crea le regioni**: compaiono regioni `BC-Resp` e `BC-Click`.
3. Ascoltare e ritoccare i confini a mano dove serve.
4. Quando soddisfatti, **applica la correzione al take**.
5. Il file originale resta intatto; `Ctrl+Z` annulla l'operazione.

### Cosa scrive sul disco

- `*_breathclick_corretto.wav` — la versione corretta (PCM 24 bit), accanto al progetto
- `*_breathclick.csv` — il report, su richiesta

Il take viene riportato al nuovo file tramite `Undo_BeginBlock`, quindi la
sostituzione è annullabile. **Il file audio originale non viene mai modificato.**

---

## Lettura dei risultati

### Il richiamo è basso sui respiri

Il respiro è troppo debole o troppo corto per le soglie attuali:

```powershell
.\bc_cli.exe analyze take.wav --sensitivity 0.7 --dump-scores s.csv
```

Nel CSV, colonna `punteggio`: se i valori sui respiri veri si fermano a 0.3–0.4,
abbassare `--breath-threshold` a 0.40. Se invece i valori sono bassi **e**
`flatness` è sotto 0.20, il respiro ha uno spettro troppo tonal: è un caso limite
per questo approccio.

### Ci sono falsi positivi sui click

Guardare la colonna `rapporto` nel CSV: un click vero supera 1000, un attacco di
respiro sta sotto 100, la voce sotto 12. Se un falso positivo ha rapporto 30–90,
arriva dal rumore di un respiro: verificare che i respiri siano stati rilevati,
perché la verifica incrociata li scarta automaticamente.

### La voce viene scambiata per respiro

Succede quando nessun candidato supera le tre soglie, o quando i candidati
vengono scartati dal controllo di contesto. Verificare che il file sia un WAV e
non un MP3: **la codifica MP3 rende silenzio tutto cio' che sta sotto la sua
soglia**, e su un take reale le pause misuravano -91 dB, cioe' il fondo scala a
16 bit. I respiri erano stati cancellati prima dell'analisi.
---

## Prestazioni attese

| Materiale | Dispositivo | Velocità |
|---|---|---|
| 6,4 s sintetici | con gate vocale | ~9× tempo reale |
| 6,4 s sintetici | CPU | ~180× tempo reale (senza gate vocale) |

Il gate vocale è la parte più costosa. La velocità dipende molto dal materiale:
l'analisi dei click è sempre molto rapida, quella dei respiri dipende da quante
finestre contengono rumore a banda larga.
