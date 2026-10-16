# Architettura

Com'è organizzato il codice e perché è fatto così.

---

## Principio guida

Il progetto ha un solo motore e tre modi di usarlo. Tutta la logica sta in
`core/`; CLI, plugin ed estensione sono soltanto involucri sottili attorno ad essa.
Questo evita la situazione precedente, in cui le stesse funzioni erano
reimplementate (e divergevano) in ogni componente.

```
                  ┌──────────────────────────────┐
                  │            core/             │
│  DSP · analisi · edit       │
                  │  documento · I/O             │
                  └──────────────┬───────────────┘
                                 │
        ┌────────────┬───────────┼───────────┬─────────────┐
        │            │           │           │             │
   ┌────▼─────┐ ┌────▼─────┐ ┌───▼────┐ ┌────▼──────┐ ┌────▼────────┐
   │  cli/    │ │ editor/  │ │ vst3/  │ │reaper_ext/│ │   tests/    │
   │ bc_cli   │ │ bc_editor│ │ plugin │ │estensione │ │   prove     │
   └──────────┘ └──────────┘ └────────┘ └───────────┘ └─────────────┘
```

---

## `editor/` — l'editor waveform

Quattro file, ognuno con un compito solo:

| File | Ruolo |
|---|---|
| `editor_window.*` | finestra principale: menu, barra, barra di stato, comandi |
| `waveform_view.*` | disegno e interazione della forma d'onda |
| `audio_player.*` | riproduzione (waveOut) |
| `editor_commands.h` | identificatori dei comandi, condivisi fra finestra e vista |

### Il disegno

Il disegno avviene su un **buffer fuori schermo**: disegnare direttamente sul
controllo produce sfarfallio a ogni movimento del mouse, e con una forma d'onda
piena il lampeggio è insopportabile.

Su un brano lungo non si possono leggere i campioni uno per uno per riempire
1500 pixel: tre minuti a 48 kHz sono 8,6 milioni di campioni, a ogni ridisegno.
`PeakCache` precalcola minimo e massimo per gruppi di campioni (128, o più su
file molto lunghi), e la vista sceglie:

- **zoom ampio** → un valore minimo/massimo per pixel, dalla cache;
- **zoom ravvicinato** (sotto 3 campioni per pixel) → la polilinea dei campioni veri.

### La riproduzione

`waveOut` con quattro blocchi da ~21 ms e `CALLBACK_EVENT`: il thread di
riempimento si sveglia quando un blocco finisce, non fa attesa attiva. Con
WASAPI si avrebbe meno latenza, ma servirebbero COM, apartment e molto più
codice: per un editor che deve far *sentire* quello che si sta modificando, 40 ms
sono impercettibili.

Due corse critiche sono state chiuse esplicitamente, perché erano reali:

- **`inFlight_`** è letto e modificato sia dal thread di riempimento sia da
  quello dell'interfaccia (`play`/`stop`). Non è un percorso realtime — l'evento
  arriva da un thread del driver e non c'è callback — quindi un mutex è la
  soluzione corretta.
- **il puntatore condiviso ai campioni** viene copiato sotto lock. Una copia non
  sincronizzata di `shared_ptr` mentre l'interfaccia lo sostituisce è una corsa
  critica, non un dettaglio. Il buffer completo resta vivo grazie al costruttore
  di alias di `shared_ptr`.

### Il rendering differito

Trascinare il bordo di una regione genera decine di modifiche al secondo, e
rigenerare l'intero buffer a ogni movimento renderebbe il trascinamento
inutilizzabile. Le modifiche marcano il documento come "da rendere" e un timer da
180 ms si occupa di farlo quando l'utente si ferma. Se l'audio sta suonando il
rendering aspetta: sostituire il buffer mentre si suona produrrebbe un salto.

---

## `core/` — il motore
### `core/dsp/` — elaborazione del segnale

| File | Contenuto |
|---|---|
| `frame_features.*` | `FrameAnalyzer`: estrae ~20 descrittori per finestra (livello, cresta, ZCR, centroidi, flatness, rolloff, flux, rapporti di banda, salienza armonica, F0, pendenza dell'inviluppo). **Non alloca.** |
| `click_detector.*` | rilevatore di click basato sull'errore di predizione del secondo ordine |
| `breath_detector.*` | rilevatore di respiri: combina flatness, gate vocale, banda, inviluppo e livello |
| `resampler.*` | `LinearResampler` con filtro Butterworth del 4° ordine in anti-aliasing |

`FrameAnalyzer::analyze()` restituisce `FrameFeatures` **per valore**. Restituire un
riferimento a un membro interno significherebbe che il risultato di una chiamata
precedente cambia dopo quella successiva: un errore facile da commettere (ed è
stato commesso durante lo sviluppo). La copia costa poche decine di byte.

> **Nota.** Il progetto non ha più uno strato di inferenza. `core/inference/` e
> `core/ai/vad_detector.*` sono stati **rimossi**: contenevano ONNX Runtime e il
> modello Silero VAD. Il gate vocale è ora la salienza armonica, calcolata da
> `core/dsp/frame_features` insieme alle altre feature spettrali, per ogni frame.
> Il pacchetto è passato da 27,1 MB a 0,4 MB e non contiene più una sola DLL di
> terze parti. Il codice rimosso è in `../da_eliminare/`.

### `core/detect/` — orchestrazione dell'analisi

`Detection`, `DetectorSettings`, `AnalysisResult` e `OfflineAnalyzer`.

`OfflineAnalyzer::analyze()` esegue:

1. **passata VAD** — ricampiona a 16 kHz in blocchi, finestre da 512 campioni,
   probabilità interpolata sulla griglia dei frame;
2. **passata respiri** — un punteggio per frame (finestra 1024, hop 256);
3. **passata click** — un punteggio per sotto-finestra da 64 campioni;
4. **estrazione delle regioni** — si entra nella soglia, si esce a `0.60 × soglia`;
5. **rifinitura** — i respiri vengono accorciati sull'inviluppo;
   i click sono rifiutati se superano la durata massima;
6. **fusione** — i click solo se praticamente contigui (4 ms), i respiri entro 60 ms;
7. **verifica incrociata** — i click che cadono dentro una regione già riconosciuta
   come respiro vengono scartati (il rumore a banda larga di un respiro produce
   picchi dell'errore di predizione che sembrano click).

Il passo 7 è ciò che elimina la maggior parte dei falsi positivi sui click.

### `core/edit/` — correzione, I/O e documento

| File | Contenuto |
|---|---|
| `wav_io.*` | lettura/scrittura WAV su percorsi UTF-8, PCM 16/24/32 e float32, `WAVE_FORMAT_EXTENSIBLE`, 1–8 canali |
| `region_editor.*` | `RegionEditor::apply()`: prima ripara i click per interpolazione lineare, poi applica una curva di guadagno in coseno rialzato |
| `audio_document.*` | il modello di editing dell'editor: regioni modificabili, fade, guadagno generale, tagli e cronologia |

La curva di guadagno è il **minimo combinato** dei contributi di tutte le regioni:
due regioni sovrapposte non si sommano, si prende la maggiore attenuazione.
Fuori dalle regioni il segnale resta **bit per bit identico** (verificato da una prova).

`RegionEditor` lavora su `RegionOperation`, un tipo neutro con la propria
attenuazione per regione. Così le stesse funzioni servono sia i rilevamenti
automatici sia le regioni modificate a mano nell'editor, dove ogni regione ha il
suo valore. Le versioni che accettano `Detection` restano come involucri.

### Il documento: perché la cronologia non copia il file

`AudioDocument` tiene un buffer di lavoro, un elenco di regioni, un fade di
ingresso/uscita e un guadagno generale. Il rendering produce una copia: il
documento non cambia mai per effetto di un'esportazione.

Le uniche operazioni che toccano il buffer sono i tagli, perché cambiano la
lunghezza e quindi la linea del tempo. Salvare una copia del buffer a ogni passo
sarebbe insostenibile: cinque minuti di stereo a 48 kHz sono 115 MB, e venti
passi sarebbero 2,3 GB. La cronologia conserva invece **i soli campioni rimossi e
la loro posizione**, come `InverseStep`:

| Modo | Significato | Usato da |
|---|---|---|
| `Replace` | rimette i campioni salvati nella stessa posizione | silenzia, guadagno su intervallo |
| `Insert` | reinserisce i campioni tolti | elimina intervallo |
| `Remove` | toglie i campioni aggiunti | inserisci silenzio |

Annulla e ripristina sono la **stessa funzione** applicata a due pile diverse:
applicando un passo inverso si costruisce contemporaneamente quello che lo
annulla, perché ciò che il buffer contiene prima del ripristino è esattamente
ciò che serve per rifare la modifica. Una sola implementazione, due direzioni.

Il caso del ritaglio mostra perché i passi sono una lista: per disfare un
ritaglio servono due reinserimenti (prima la testa, poi la coda), e l'inverso di
una sequenza si applica in ordine contrario.

### Perché il documento sta in `core/` e non nell'editor

Perché è **verificabile senza interfaccia grafica**. `bc_document_tests` prova
tagli, regioni, fade, rendering e soprattutto il ritorno esatto dopo
annullamento — campione per campione — senza aprire una finestra. Se il modello
fosse dentro il codice della GUI, l'unico modo di provarlo sarebbe a mano.

---

## `vst3/` — il plugin

Il plugin è diviso in sei file, non in un unico file da 2500 righe.

| File | Ruolo |
|---|---|
| `parameters.h` | unica fonte di verità per ID, intervalli, conversioni e valori predefiniti |
| `analysis_engine.*` | thread di analisi + ring buffer lock-free |
| `processor.*` | callback audio: solo guadagno campione per campione |
| `controller.*` | parametri verso l'host, conversione in stringhe |
| `editor.*` | GUI Win32 |
| `runtime_state.*` | stato condiviso fra thread audio e GUI |

### Il percorso audio

```
thread audio                                   thread di analisi
────────────                                   ─────────────────
process()
  ├─ pushAudio()  ──▶ ring buffer lock-free ──▶ consuma campioni
  │                     (nessuna attesa)          ├─ FrameAnalyzer
  ├─ legge 6 atomiche                             ├─ BreathDetector
  ├─ calcola il guadagno                          ├─ ClickDetector
   └─ applica la rampa                             └─ (nessuna inferenza)
     campione per campione                             │
        ▲                                             │
        └──────── breathActive / clickActive ◀────────┘
```

`process()` **non** alloca, **non** prende lock, **non** scrive su file, **non**
esegue inferenza e **non** lancia eccezioni. I puntatori di canale nulli (canali
silenziosi in VST3) vengono sostituiti con un buffer di zeri preallocato.

L'audio viene inviato all'analisi **anche in bypass**: se l'analisi si fermasse, al
rientro dal bypass servirebbero centinaia di millisecondi prima che il rilevatore
torni operativo.

### Perché non c'è più la GPU

Con ONNX Runtime è stato rimosso anche il percorso CUDA. Non è una perdita, ed è
una scelta misurata.

Il progetto aveva un percorso GPU completo, con CUDA 12.8 e cuDNN 9. Su 96
secondi di audio, stessa analisi:

| Configurazione | Tempo totale | Solo la parte inferenza |
|---|---|---|
| solo DSP | **0,527 s** | — |
| gate vocale su CPU | 0,849 s | 0,322 s |
| gate vocale su GPU CUDA | 2,665 s | 2,138 s |

La GPU costava **6,6 volte di più per chiamata**, e il divario non si chiudeva
allungando il file (da 6,4 a 96 secondi passava da 4,4× a 6,6×): non un costo di
avvio, ma il costo per chiamata. Il modello era piccolo e lavorava su finestre da
512 campioni (32 ms), quindi circa 0,7 ms di trasferimento e lancio dei kernel
contro 0,1 ms di calcolo. Latenza di bus, non potenza di calcolo.

Togliendo il modello, il percorso GPU non ha più nulla su cui girare — e con
esso spariscono 13 MB di runtime per componente, la scelta del dispositivo,
e la possibilità che una macchina si comporti diversamente da un'altra.

### Limite noto

Lo stato mostrato dalla GUI (`runtime_state.*`) è **globale al processo**: con più
istanze del plugin aperte contemporaneamente, tutte le finestre mostrano i valori
dell'ultima istanza attiva. Per un plugin di questo tipo — normalmente usato una
volta per traccia — è un compromesso accettabile, ma va conosciuto.

---

## `reaper_ext/` — l'estensione

Una sola unità di compilazione. La registrazione usa l'API moderna:

```cpp
custom_action_register_t action = {};
action.uniqueSectionId = 0;          // sezione Main
action.idStr  = "BREATHCLICK_ANALYZE";
action.name   = "BreathClick: analizza la traccia selezionata";
int commandId = pluginInfo->Register("custom_action", &action);
```

e un unico hook per tutti i comandi:

```cpp
bool hookCommand(KbdSectionInfo*, int command, int val, int val2, int relmode, HWND);
pluginInfo->Register("hookcommand2", hookCommand);
```

La versione precedente passava una **stringa** a `gaccel` (che vuole un
`gaccel_register_t*`) e un **puntatore a una struct locale** a `command_id` (che
vuole una stringa): le azioni non comparivano e REAPER poteva crashare.

### L'unità di lavoro è la traccia, non l'item

Una voce è quasi sempre composta da più item (comping, punch-in). Lavorare
sull'item selezionato lascerebbe fuori la maggior parte del materiale, quindi
`resolveTargetTrack()` risolve la traccia selezionata (con ripiego sulla traccia
dell'item selezionato) e tutto il resto lavora su quella.

L'analisi costruisce **un unico buffer continuo** disponendo gli item sulla linea
del tempo di progetto, con silenzio nei buchi e somma dove si sovrappongono.
Analizzare un buffer continuo invece di item separati ha un vantaggio concreto:
gli stati interni dei rilevatori — la mediana dell'errore di predizione per i
click, il fondo di rumore per i respiri — non vengono azzerati a ogni confine di
item, che è esattamente il comportamento che serve.

I rilevamenti escono in **tempo di progetto**, così marker, envelope e tagli si
allineano direttamente alla timeline senza sommatorie sparse nel codice.

`D_PLAYRATE` viene letto e applicato: se un item è stirato e lo si ignora, i
rilevamenti finiscono in un punto sbagliato della timeline.

### Il controllo di coerenza

Se dopo l'analisi gli item della traccia cambiano numero o posizione, i
rilevamenti cadrebbero altrove. `targetTrackMatchesAnalysis()` confronta
l'impronta registrata con lo stato attuale e **rifiuta di procedere** invece di
scrivere marker e attenuazioni nel posto sbagliato.

### L'envelope di volume

Due dettagli che, se sbagliati, rendono la funzione silenziosamente inutile:

1. **In Trim/Read REAPER ignora l'envelope.** I punti ci sarebbero ma non si
   sentirebbero. L'estensione passa a **Read** solo se il modo è Trim/Read, per
   non sovrascrivere Touch/Latch/Write scelti dall'utente, e lo fa dentro il
   blocco di undo.
2. **Le API envelope lavorano sul valore grezzo del punto.** Con il "fader
   scaling" attivo, scrivere il guadagno grezzo darebbe un'attenuazione sbagliata:
   si converte con `ScaleToEnvelopeMode` in scrittura e `ScaleFromEnvelopeMode` in
   lettura.

L'attacco e il rilascio non sono costanti duplicate: si prendono da `EditSettings`
del motore, così l'envelope disegna la stessa rampa che la correzione audio
scrive nel WAV, senza una seconda verità da tenere allineata.

---

## `shared/synthetic_audio.h`

Generatore di materiale di prova con **verità a terra**: sa esattamente dove sono i
respiri e i click che inserisce. È l'unico modo per misurare richiamo e falsi
positivi in modo oggettivo e ripetibile.

Contiene anche `makeVoiceOnlyTake()` e `makeSilenceTake()`, che verificano le due
modalità di errore più importanti: scambiare la voce per un respiro e rilevare
qualcosa nel silenzio.

---

## Scelte di progetto

**Perché un rilevatore DSP per i click e non una rete neurale.**
Il file `click-detector.onnx` che il progetto si portava dietro era in realtà un
Vision Transformer per immagini. Un rilevatore basato sull'errore di predizione
raggiunge il 100 % di richiamo con zero falsi positivi su materiale di riferimento,
non richiede un modello, non richiede GPU e non può "sbagliare modello".

**Perché niente NPU e niente DirectML.**
Non funzionavano e non erano verificabili. È stato preferito un percorso
GPU-con-fallback-CPU che è realmente collaudato.

**Perché niente personalizzazione con LoRA.**
`LoRAAdapter` e `ModelManager` erano codice irraggiungibile e
`lora-adapter.safetensors` proveniva da un repository estraneo (`ast-brazilian-LoRA`).
È stato rimosso invece di essere presentato come funzionalità. Il percorso naturale
per una futura personalizzazione è un classificatore leggero addestrato sulle
`FrameFeatures`, che il motore già calcola.

**Perché il vecchio `trainer_cli` è stato rimosso.**
Il suo ingresso era il mel-spettrogramma normalizzato per frame, senza contesto
temporale: non può imparare a distinguere un respiro dalla voce, e comunque il suo
output non era collegato ad alcun rilevatore. Aveva test che passavano, ma non
produceva nulla di utilizzabile.
