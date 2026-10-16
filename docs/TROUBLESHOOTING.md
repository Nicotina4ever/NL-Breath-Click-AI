# Problemi e soluzioni

---

## Compilazione

### `CMake non trovato`

Lo script cerca CMake in questi percorsi, nell'ordine:

1. `AI_BreathClick\cmake-3.28.6-windows-x86_64\bin\cmake.exe`
2. `C:\Program Files\CMake\bin\cmake.exe`
3. `C:\Program Files (x86)\CMake\bin\cmake.exe`
4. il `PATH`

Se CMake è altrove, passarlo esplicitamente oppure aggiungerlo al `PATH`.

### `MSB1009: file di progetto inesistente`

Succede se si richiede un target che non esiste. I target reali sono:

| Target | Prodotto |
|---|---|
| `bc_cli` | `bc_cli.exe` |
| `bc_tests` | `bc_tests.exe` |
| `BreathClickVST3` | `BreathClickVST3.vst3` |
| `reaper_breathclick` | `reaper_breathclick.dll` |
| `bc_plugin_check` | `bc_plugin_check.exe` |
| `validator` | `validator.exe` (SDK Steinberg) |

Per elencarli tutti: `cmake --build build --target help`.

### Errori di compilazione in `vstgui4`

Non devono comparire: VSTGUI è **disabilitato** (`SMTG_ENABLE_VSTGUI_SUPPORT=OFF`)
perché la GUI di questo plugin è scritta direttamente su Win32. Se ricompaiono,
verificare che la riga sia presente in `CMakeLists.txt` prima di
`smtg_enable_vst3_sdk()`.

### `SMTG_...` o SDK non trovato

Il progetto richiede:

- `VST_SDK/vst3sdk` (SDK VST3)
- `third_party/reaper_sdk` (SDK REAPER)

Se mancano, la configurazione avvisa e salta il componente corrispondente. Si può
compilare il resto con:

```powershell
cmake -S . -B build -DBC_BUILD_VST3=OFF -DBC_BUILD_REAPER=OFF
```

---

## Installazione

### REAPER non vede le azioni BreathClick

Verificare che in `%APPDATA%\REAPER\UserPlugins` ci sia `reaper_breathclick.dll`.

L'estensione non ha dipendenze esterne: nessuna DLL da affiancare, nessun modello
da caricare. Se la DLL c'è, si carica.

Poi riavviare REAPER (l'estensione si carica solo all'avvio) e cercare
`BreathClick` nella lista azioni. Il caricamento è **silenzioso**: non compare
nessun messaggio in console, e non è un problema.

### Il plugin VST3 non compare nel DAW

Il bundle deve contenere il binario, e basta: non ci sono dipendenze esterne.
Verificare che in `BreathClickVST3.vst3\Contents\x86_64-win\` ci sia:

```
BreathClickVST3.vst3     (il binario)
```

Se l'installer ha messo il plugin nella cartella utente
(`%LOCALAPPDATA%\Programs\Common\VST3`) perché quella di sistema non era
scrivibile, quel percorso va aggiunto fra le cartelle VST del DAW.

### Il pacchetto risulta incompleto

`package_release.ps1` controlla il contenuto mentre lo costruisce e fallisce con
l'elenco di cosa manca. Se segnala un file assente dopo aver cambiato le regole di
installazione di CMake, di solito la cartella di build non è stata riconfigurata:
eseguire `.\build.ps1` (che riconfigura) e poi ripetere.

---

## Rilevamento

### Troppi falsi positivi sui click, tutti dentro i respiri

Non dovrebbe accadere: la verifica incrociata scarta i click che cadono dentro una
regione riconosciuta come respiro. Se accade, significa che **i respiri non sono
stati rilevati**. Verificare con:

```powershell
.\bc_cli.exe analyze take.wav --dump-scores s.csv
```

e controllare le righe `respiro` nel CSV.

### Il rilevamento dei respiri non trova nulla

> **STATO DEL RILEVAMENTO RESPIRI — LEGGERE PRIMA DI TUTTO**
>
> Il rilevamento dei respiri **non è affidabile su voce reale**, e non è un
> problema di configurazione: è un limite noto e misurato.
>
> Su 13 take reali (22,4 minuti) trova **136 candidati**, 6,1 al minuto. Il numero
> è plausibile, ma **la maggior parte non sono respiri**: in un file esaminato in
> dettaglio, 27 candidati su 28 cadevano **dentro il parlato** ed erano sibilanti
> ("s", "f"), non respiri.
>
> **Perché.** Un respiro e una esse sono lo stesso suono: rumore a banda larga,
> non armonico, livello simile. Misurato su 1568 candidati:
>
> | Feature | Respiro | Consonante |
> |---|---|---|
> | flatness | 0,308 | 0,332 |
> | armonicità | 0,430 | 0,408 |
> | **livello** | **-43 dB** | **-28 dB** |
>
> Flatness e armonicità sono **sovrapposte**: nessuna soglia su quelle due può
> separarli. Il livello separa di 15 dB, ma la regola che ne deriva non è ancora
> tarata in modo da reggere sia il materiale vero sia il segnale di prova.
>
> **Cosa fare adesso:** usare `--csv` per esportare i candidati e **rivederli a
> orecchio** nell'editor. Il rilevatore serve come *proposta*, non come risposta.
> L'editor è lo strumento affidabile: lì si ascolta e si corregge.

### Il rilevamento dei respiri non trova nulla

Se non trova **nessun** candidato, il file probabilmente non contiene respiri
udibili. Non è un difetto: verificalo ascoltando.

Attenzione agli **MP3**: la codifica rende silenzio tutto ciò che sta sotto la sua
soglia. Su un take reale le pause misuravano **-91 dB**, cioè il fondo scala a 16
bit — i respiri erano stati cancellati dall'MP3 prima dell'analisi. **Usare sempre
WAV.**

Se trova **troppo pochi** candidati, allargare le tre soglie:

```powershell
.\bc_cli.exe analyze take.wav --breath-threshold 0.20
```

### La voce viene scambiata per respiro

Il rilevatore richiede tre condizioni insieme: rumore a banda larga, assenza di
voce e livello sufficiente. Se la voce passa, alzare la soglia.

Ma il caso più frequente è l'opposto, ed è quello descritto sopra: **le consonanti
sibilanti che passano per respiri**. Su quelle le tre soglie non bastano, perché
una "s" e un respiro hanno flatness e armonicità quasi identiche.
### Il file corretto ha dei "buchi" udibili

L'attacco o il rilascio sono troppo corti. Aumentarli:

```powershell
.\bc_cli.exe process take.wav pulito.wav --breath-reduction -12
```

Nel plugin: aumentare **Attacco** e **Rilascio**.

### Un click è stato riparato ma si sente ancora

La riparazione per interpolazione funziona bene su click brevi (1–3 campioni).
Su click lunghi il risultato peggiora. Il rilevatore rifiuta i click oltre 45 ms
(impostabile), ma sotto quella soglia un click lungo resta difficile. In questi casi
conviene l'attenuazione invece della riparazione:

```powershell
.\bc_cli.exe process take.wav pulito.wav --no-repair --click-reduction -30
```

---

## Plugin

### Non compare nel DAW

1. Verificare che il bundle sia nella cartella giusta:
   `C:\Program Files\Common Files\VST3\BreathClickVST3.vst3`
2. Verificare che la struttura interna sia
   `BreathClickVST3.vst3\Contents\x86_64-win\BreathClickVST3.vst3`
3. Forzare una nuova scansione dei plugin nel DAW.

### Compare ma non si apre la finestra

La GUI è Win32 diretta. Se non si apre, provare a rimuovere e reinserire il plugin.
Per diagnosticare:

```powershell
.\build\bin\Release\bc_plugin_check.exe "C:\Program Files\Common Files\VST3\BreathClickVST3.vst3\Contents\x86_64-win\BreathClickVST3.vst3"
```

Questo carica il plugin, istanzia processore e controller ed elabora 200 blocchi
reali: se passa, il problema è nel DAW o nella GUI, non nel plugin.

### Glitch o drop-out durante la riproduzione

Non dovrebbero esserci: `process()` non alloca, non prende lock e non esegue
inferenza. Se si sentono:

1. Aumentare la dimensione del buffer audio del DAW.
2. Verificare di non aver forzato `Dispositivo = GPU` in tempo reale.
3. Guardare il valore `Sample scartati` nella GUI: se cresce, il thread di analisi
   non riesce a stare dietro al flusso audio.

### Lo stato mostrato è di un'altra traccia

Limite noto e documentato: lo stato condiviso è **globale al processo**. Con più
istanze aperte, tutte le finestre mostrano i valori dell'ultima istanza attiva.
L'elaborazione audio è comunque corretta e indipendente per ogni istanza.

---

## Estensione REAPER

### Le azioni non compaiono nella lista

1. Verificare che la DLL sia in `%APPDATA%\REAPER\UserPlugins\`
2. Riavviare REAPER

Non c'è nulla da controllare in console: **il caricamento è silenzioso di
proposito**. Un'estensione che scrive all'avvio apre una finestra che l'utente non
ha chiesto.

Per sapere se è caricata, cercare `BreathClick` nella lista azioni: se le 12 azioni
ci sono, è caricata. Se non ci sono, la DLL non è stata caricata: verificare il
percorso e che il file non sia stato rinominato.

### `Impossibile ottenere la sorgente audio del take`

L'accessor di REAPER funziona con sorgenti audio reali. Su item MIDI, su item
vuoti o su take congelati non c'è audio da leggere. Selezionare un item audio.

### `Nessun campione letto dal take`

L'item è troppo corto, oppure è mutato, oppure la sorgente non è decodificabile.
Provare a renderizzare prima la traccia.

### L'analisi è lenta

La lettura passa dal mixer di REAPER, che decodifica in tempo reale. Su progetti
grandi conviene applicare la correzione a un item alla volta.

---

## Diagnostica


### `bc_plugin_check` — verificare il plugin

```powershell
.\build\bin\Release\bc_plugin_check.exe percorso\BreathClickVST3.vst3
```

Carica il modulo, istanzia processore e controller, configura il processamento ed
elabora 200 blocchi reali. Verifica anche che l'uscita non sia silenziosa.

### `validator` — conformità allo standard VST3

```powershell
.\build\bin\Release\validator.exe build\dist\VST3\BreathClickVST3.vst3
```

Il validator ufficiale Steinberg. Risultato atteso:

```
Result: 47 tests passed, 0 tests failed
```

### Che cosa è stato spostato in `da_eliminare`

Se un file che si cercava non c'è più, è in `K:\AI\Auto_Editing\da_eliminare\`.
Nulla è stato cancellato. Il registro dei movimenti è in
`da_eliminare\_moved_log.txt`.

I motivi dei trasferimenti più importanti:

| Spostato | Motivo |
|---|---|
| `core/include/core/dsp/mel_spectrogram.h`, `core/src/dsp/mel_spectrogram.cpp` | sostituito da `FrameFeatures` |
| `core/LoRAAdapter.*`, `core/src/ai/model_manager.*`, `core/src/ai/voice_profiler.*` | codice irraggiungibile; l'adattatore LoRA veniva da un repository estraneo |
| `models/lora-adapter.safetensors`, `models/click-detector.onnx.bak` | il primo non era collegato a nulla, il secondo era un Vision Transformer per immagini da 343 MB |
| `trainer_cli/` | ingresso mel normalizzato per frame, senza contesto temporale: non può distinguere respiro da voce, e l'output non era collegato ad alcun rilevatore |
| `third_party/fftw/`, `third_party/libsndfile/` | sostituiti da kissfft compilato dai sorgenti e dall'I/O WAV interno |
| `core/ipc/`, `core/util/`, `core/OrtInference.*` | codice morto |
| `build_vst3/`, `TEST/`, `release/` | compilazioni superate |
