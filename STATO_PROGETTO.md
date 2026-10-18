# STATO DEL PROGETTO — 18 ottobre 2026

Questo file serve a riprendere il lavoro **da una sessione nuova** senza
dover rileggere tutta la conversazione precedente.

Se stai iniziando adesso: leggi questo, poi `AI_Fiati/STATO_ADDESTRAMENTO.txt`.

---

## Cos'è BreathClick

Editor + CLI + script Lua per togliere respiri e click dal voice over.
L'audio originale **non viene mai modificato**: le correzioni si applicano
su una copia e ogni operazione e' annullabile.

**Non c'è nessun VST3 e nessuna estensione C++ installata.**
Sono stati tolti di proposito: l'estensione veniva caricata da REAPER a ogni
avvio anche quando non la si usava. Al suo posto ci sono script Lua, che
REAPER legge solo quando lanci l'azione.

---

## Cosa funziona, verificato

| Componente | Stato | Prova |
|---|---|---|
| **Editor** `bc_editor.exe` | 589 KB, multi-traccia, profili, importa regioni AI | 21/21 controlli funzionali |
| **CLI** `bc_cli.exe` | 512 KB, analyze / process / silence / regioni / selftest | selftest SUPERATO |
| **Script Lua** (7 file) | pannello ReaImGui con modello, soglie, anteprima, azioni | 7/7 compilano, provati in REAPER |
| **Prove automatiche** | 9/9 CTest | `ctest -C Release` |
| **Rete neurale** | 14→8→1 compilata, 3.483 byte | pesi identici al Python |

### Numeri misurati

Sui 4 file con verita' a terra (fiati attesi: 3, 12, 6, 9):

```
DSP severo (sensibilita' 0.8)        errore 10
rete su DSP severo                   errore  8
rete su DSP generoso (1.0)           errore  5
```

`--rete` alza la sensibilita' da solo. La rete **non trova** i fiati:
sceglie fra quelli che il DSP propone. Se il DSP e' severo non le arrivano.

---

## Architettura, e perche'

```
audio.wav
   |
   v
DSP (soglie)  --->  candidati  --->  RETE NEURALE  --->  regioni
                                          |
                                    pesi compilati (3,4 KB)
                                    oppure pesi.json di un profilo
```

**La rete e' piccola e compilata di proposito.**
Respiro-en (33,7 MB, PyTorch, 1 GB di runtime) funziona ma non si puo'
distribuire. Una rete da 3,4 KB compilata costa zero: nessuna DLL, nessun
file da caricare. E' il compromesso che rende il pacchetto 1,1 MB.

**I pesi possono venire da un file** (`models/<nome>/pesi.json`) oppure
essere quelli compilati. Cosi' si possono avere piu' modelli e sceglierli
dal pannello **senza ricompilare**.

---

## Il ciclo di addestramento

```
1. correggi le regioni a orecchio
   (pannello REAPER: Analizza -> cancella/sposta -> Esporta annotazioni)
   oppure (editor: cancella/cambia tipo -> File > Esporta correzioni)

2. python AI_Fiati/strumenti/addestra_estrai_dataset.py
   python AI_Fiati/strumenti/addestra_rete.py        (rete 14->8->1)
   python AI_Fiati/strumenti/addestra_modello.py     (retta, per confronto)

3. la rete finisce in core/include/core/detect/breath_model_net.h
   ricompilare

4. oppure: copiare pesi_rete.json in models/<nome>/pesi.json
   e sceglierlo dal menu Modello, senza ricompilare
```

---

## Cosa manca

### 1. Il fiato a 17 s (il limite piu' importante)

Sul file `01-261015_1919.wav` la verita' e' 3 fiati a 7.0, 14.5, 17.0 s.
Il sistema ne trova **2**.

La rete lo riconosce quando lo vede (probabilita' 0,976), ma **il DSP non
glielo propone**: viene scartato dai gate prima. Nemmeno a sensibilita' 1.0
diventa un candidato.

Per risolverlo serve un cambio architetturale: far valutare alla rete **ogni
frame**, non solo i candidati del DSP. Oppure abbassare i gate e lasciare
che sia la rete a decidere.

### 2. Pochi dati

717 esempi etichettati, di cui **62 positivi**, da 3 file.
Accuratezza bilanciata 0,724. La rete sbaglia ancora: classifica come fiato
il rumore a 10,1 s.

`addestra_modello.py` si rifiuta di addestrare se le annotazioni vengono da
un solo file, per non produrre un modello che si misura da solo.

### 3. Da provare a mano

- il pannello in REAPER con il selettore Modello (appena aggiunto)
- l'installer, provato solo con `-Prova` mai eseguito davvero
- il profilo `esempio_trattato`, con soglie inventate e mai validate

---

## Dove sono le cose

```
K:\AI\Auto_Editing\
  AI_BreathClick\                 il progetto (git, 21 commit, repo 539 KB)
    core\                         il motore
      include\core\detect\
        breath_model_net.h        LA RETE (generata, non modificare a mano)
        breath_model.h            la retta (per confronto)
        breath_model_eval.h       applica pesi e rete
      src\detect\offline_analyzer.cpp    dove si decide cos'e' un fiato
    cli\main.cpp                  analyze, --ai, --rete, --profile
    editor\                       editor Win32
    reaper_lua\                   7 script + LEGGIMI
    models\                       base, addestrato, esempio_trattato
    installer\install.ps1         riscritto per la 3.1.0
  AI_Fiati\                       gli strumenti Python (NON in git)
    strumenti\                    addestra_*.py, esporta_*.py, prova_*.py
    modello\respiro-en.pt         33,7 MB, la rete grande (non distribuita)
    _lavoro\modello\              dataset.json, pesi.json, pesi_rete.json
    STATO_ADDESTRAMENTO.txt       perche' l'AI non e' ancora affidabile
  materiale_flat\                 i take dell'utente
    analisi a mano\*.csv          marker esportati da REAPER (verita' a terra)
  da_eliminare\                   roba vecchia, si puo' cancellare
```

---

## Comandi utili

```powershell
# compilare e provare
cd K:\AI\Auto_Editing\AI_BreathClick
.\build.ps1 -Clean -Test

# solo compilare
& .\cmake-3.28.6-windows-x86_64\bin\cmake.exe --build build --config Release

# installare
.\installer\install.ps1 -Prova        # mostra cosa farebbe
.\installer\install.ps1               # installa davvero

# analizzare con la rete
.\build\bin\Release\bc_cli.exe analyze take.wav --rete

# confrontare i metodi
.\build\bin\Release\bc_cli.exe analyze take.wav                  # DSP
.\build\bin\Release\bc_cli.exe analyze take.wav --ai             # retta
.\build\bin\Release\bc_cli.exe analyze take.wav --rete           # rete
```

---

## Regole che ci siamo dati

1. **Mai modificare l'audio originale.** Le correzioni su una copia.
2. **Niente placeholder.** Se una cosa e' collegata ma non migliora i
   risultati, va detto: "collegato" non e' "funzionante".
3. **Misurare, non supporre.** Ogni affermazione su miglioramenti va
   accompagnata da un numero misurato sui file con verita' a terra.
4. **I file di verita' a terra non entrano nell'addestramento.** Servono a
   misurare, altrimenti ci si racconta una favola.
5. **Committare spesso.** La troncatura di `editor_window.cpp` del 16/10
   e' costata 53 funzioni riscritte perche' non c'era git.

---

## Se riprendi da qui

La domanda aperta piu' importante e' **come far arrivare alla rete il fiato
a 17 s**. Le due strade:

**A. Far valutare alla rete ogni frame** invece dei soli candidati.
   Piu' lavoro, ma e' quella che risolve il problema alla radice.

**B. Abbassare i gate del DSP e lasciare che sia la rete a scartare.**
   Piu' semplice, ma la rete deve essere abbastanza buona da reggere il
   rumore: oggi non lo e' (classifica il rumore a 10,1 s come fiato).

Prima di scegliere: **piu' dati**. 62 esempi positivi sono pochi per
distinguere A da B.
