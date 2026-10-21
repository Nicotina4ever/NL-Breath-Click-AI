# BreathClick Next — Audit del materiale esistente

Data: 21 ottobre 2026
Stato: **audit completato; nessuna modifica al codice.** Questo documento serve
come base per la proposta di architettura (`NEXT_ARCHITETTURA.md`).

Repository: `AI_BreathClick`, commit `35f7946`, working tree pulito.
Snapshot locale creato prima di qualsiasi modifica:

- tag Git `pre-breathclick-next-2026-10-21`;
- branch `next`;
- bundle completo in
  `AI_Fiati/_lavoro/backup_git/2026-10-21/AI_BreathClick_before_next.bundle`.

---

## 1. Cosa è stato letto e verificato

Sono stati letti:

- tutto `patch_correttive/`: i due `LEGGIMI`, `RECUPERO_FASE1.md`,
  `RECUPERO_FASE2.md`, i due diff (statistiche e contenuto), i 19 file
  modificati della Fase 2, i test Lua/Python, `PRIMA_DI_INSTALLARE.txt`,
  `SHA256_FILE_MODIFICATI.txt`;
- il repository: `core/`, `cli/`, `editor/`, `reaper_lua/`, `training/`,
  `tests/`, `installer/`, `scripts/`, `models/`, `docs/`, `build.ps1`,
  `deploy_reaper.ps1`, `addestra_tutto.ps1`, `CMakeLists.txt`;
- i dati: `AI_Fiati/_lavoro/modello/` (annotazioni, dataset, rete, pesi,
  candidati), `AI_Fiati/strumenti/` (valuta, verità, training);
- `materiale_flat/` (44 WAV, 48 kHz mono 24 bit, 20–377 s), le analisi a mano
  e il progetto `Test_BreathClick.rpp`;
- l'archivio `da_eliminare/riordino_19-10/` per Respiro-en, ONNX, VST3/SDK e
  pacchetto 3.0;
- la VST3 iZotope presente nel workspace (solo come riferimento locale, **non
  distribuibile**).

Verifiche eseguite su questa macchina Windows:

- `ctest -C Release` sul build esistente: **10/10 test superati** (34 s);
- `valuta.py` sui 4 file annotati con la CLI attuale;
- valutazione sperimentale di Respiro-en (PyTorch locale, solo ricerca) sugli
  stessi 4 file e su `u87 e gli altri.wav`;
- confronto DSP / rete attuale / Respiro-en / unione dei candidati.

Non è stato possibile verificare ascoltando l'audio, né eseguire REAPER in
modo interattivo: **tutti i giudizi acustici e di editing REAPER restano
aperti** e sono elencati nella sezione 7.

---

## 2. Mappa dei componenti attuali

### 2.1 Motore C++ (`core/`, `cli/`)

| Componente | File principali | Cosa fa oggi | Stato |
|---|---|---|---|
| Feature per frame | `core/dsp/frame_features.*` | livello, flatness, armonicità, centroide, ZCR, bande, F0 | maturo, testato |
| Rilevatore respiri DSP | `core/dsp/breath_detector.*` | punteggio per frame + gate di pausa/contesto | funziona ma richiamo 68% |
| Rilevatore click | `core/dsp/click_detector.*` | errore di predizione del 2° ordine | testato, non prioritario |
| Analizzatore offline | `core/detect/offline_analyzer.cpp` (744 righe) | orchestrazione, merge, modello, output | **punto da sostituire** |
| Candidati larghi | `core/detect/candidates.*` | regioni con armonicità < 0.90 e ≥ 40 ms | utile, ma dipendente dal DSP |
| Feature di segmento | `core/detect/segment_features.*` | 14 grandezze, una sola definizione | buono, da conservare |
| Modello compilato | `breath_model*.h`, `breath_model_eval.h` | regressione 14→1 e rete 14→16→1 | **da ritirare** (troppo debole) |
| Profili | `core/model/model_profile.*` | manifest + pesi da `models/` | idea valida, formato da rifare |
| WAV I/O | `core/edit/wav_io.*` | PCM 16/24/32, float, extensible | solido, riusabile |
| Editor audio | `editor/` (93 KB + 37 KB GUI) | editor standalone Win32 | **da valutare per BreathClick Studio**: waveform/player recuperabili, shell da riscrivere |
| CLI | `cli/main.cpp` (1516 righe) | analyze, process, regioni, candidati, silence, selftest | base da rifare, comandi utili |

### 2.2 REAPER Lua (`reaper_lua/`)

| Script | Ruolo | Problema |
|---|---|---|
| `BreathClick_Main.lua` | pannello ReaImGui | analisi sincrona (blocca REAPER), regioni globali, pulsante Dimezza legacy |
| `BreathClick_lib.lua` | libreria | `accorcia_fiati` fa tagli+ripple globali; export annotazioni fragile |
| `BreathClick_Analizza*.lua` | azioni separate | nessuna ownership per item |
| `BreathClick_Annota.lua` | annotazione manuale | regione globale, non associata alla take |
| `BreathClick_Dimezza/Taglia.lua` | taglio legacy | **pericoloso**: sposta la timeline |
| `BreathClick_Pulisci.lua` | pulizia regioni | cancella per prefisso, non per proprietà |
| `BreathClick_Diagnostica.lua` | diagnostica | utile, da mantenere come idea |

La Fase 2 introduce `BreathClick_safe_edit.lua`: è il primo tentativo serio di
circoscrivere l'editing. Ha test su host simulato, ma:

- attenua con **split dell'item + volume della take**, senza crossfade;
- non è stata provata in REAPER reale né su Windows;
- l'associazione marker→item vive solo in memoria del pannello;
- export correzioni, verità e addestramento sono sospesi;
- `Taglia`/`Dimezza` restano bloccati.

**Conclusione:** l'idea di circoscrivere l'editing è giusta; il meccanismo
split+volume non è ancora un motore di editing professionale.

### 2.3 Dati e addestramento (`AI_Fiati/`)

| Voce | Valore | Problema |
|---|---|---|
| File annotati | 4 (2209, 1919, 1921, 1922) | copertura parziale |
| Fiati annotati | 31 | troppo pochi |
| Dataset attuale | 800 eventi, 72 positivi | negativi dedotti da annotazioni incomplete |
| Modello | 14 feature → 16 → 1 | leave-one-file-out 0.702; fit 1.000 |
| Verità a terra | 2209/1921/1922 da `annotazioni.txt`; 1919 da punti | 1921/1922 hanno marker da 100 ms, non confini reali |
| `u87 e gli altri.wav` | 376.8 s, parlante diverso | **nessuna verità**: non misurabile |

Problema concettuale grave: `addestra_estrai_dataset.py` etichetta 0 ogni
candidato che non coincide con un'annotazione. Se l'annotazione è incompleta,
il dataset insegna che fiati reali non esistono. Lo `STATO_PROGETTO` lo
riconosce, ma la pipeline attuale non lo impedisce in modo strutturale.

### 2.4 Packaging e distribuzione

| Componente | Stato |
|---|---|
| `build.ps1` | richiede Visual Studio + CMake; compila anche l'editor |
| `installer/install.ps1` | copia CLI/editor/script; richiede build locale; messaggi ancora legati a VST3/estensione |
| `installer/bootstrap/Program.cs` | bootstrap C# con payload ZIP; testi e argomenti obsoleti (`-Uninstall` vs `-Disinstalla`, VST3, versione 3.0.0) |
| `scripts/build_installer_exe.ps1` | compila il bootstrap con `csc`; richiede `package_release.ps1` che non è più nel repo |
| `deploy_reaper.ps1` | buona base, da riscrivere per la nuova configurazione |
| Dipendenze runtime | oggi nessuna DLL: solo DSP. Con un modello ONNX servirà ONNX Runtime |

Non esiste ancora un pacchetto installabile da un utente che non abbia Visual
Studio, CMake o Python.

### 2.5 Documentazione

- `README.md`, `STATO_PROGETTO.md`, `reaper_lua/LEGGIMI.txt`: utili ma
  raccontano lo stato precedente.
- `docs/ARCHITETTURA.md`: **obsoleto** (parla di VST3 ed estensione C++ che non
  esistono più).
- `docs/GUIDA_USO.md`, `INSTALLAZIONE.md`, `TROUBLESHOOTING.md`: da verificare
  e riscrivere.
- Le patch Fase 1/2 sono ben documentate e oneste sui limiti.

---

## 3. Difetti bloccanti, in ordine di priorità

1. **Editing REAPER non ancora sicuro e verificato.**
   Le regioni sono globali al progetto; l'attenuazione Fase 2 divide gli item
   senza crossfade; l'undo è simulato, non reale. `Taglia`/`Dimezza` spostano
   la timeline. Questo è il rischio numero uno per i progetti degli utenti.

2. **La valutazione non è ancora una valutazione.**
   La verità è incompleta; i falsi positivi sono un limite superiore, non un
   numero vero; 1919 ha solo tre punti approssimati. Senza una verità completa
   per registrazione non si può dire se un modello è meglio di un altro.

3. **Il modello attuale è un vicolo cieco.**
   72 positivi, 14 feature, LOFO 0.702, fit 1.000: è memorizzazione, non
   generalizzazione. Anche la modalità "larga" non batte il DSP in modo stabile.
   Inoltre il modello **dipende dai candidati DSP**: se il DSP scarta un fiato,
   la rete non lo vede mai.

4. **Nessun modello preaddestrato è stato valutato.**
   Respiro-en era stato archiviato senza un confronto sistematico. La prima
   misura fatta oggi (sezione 4) mostra che è complementare al DSP, non che sia
   la soluzione: va valutato con verità completa.

5. **Analisi sincrona.**
   `reaper.ExecProcess` blocca REAPER. Per file lunghi o più item è un blocco
   dell'interfaccia, esplicitamente vietato dai requisiti.

6. **Nessuna distribuzione reale.**
   Installer incompleto, percorsi `K:\AI\Auto_Editing` cablati, training
   dipendente da Python, nessun test su macchina pulita.

7. **Igiene del repository.**
   Editor standalone (130 KB di GUI), VST3/estensione già rimossi ma ancora
   citati, script legacy pericolosi, documenti obsoleti, `build/` con binari
   vecchi. Va archiviato ciò che non serve, senza cancellare la conoscenza.

---

## 4. Misure eseguite oggi

### 4.1 Test automatici esistenti

`ctest -C Release` sul build Windows esistente: **10/10 superati**.
Questo prova che il codice attuale compila e che i test esistenti passano.
**Non prova nulla sull'accuratezza acustica né su REAPER.**

### 4.2 Baseline DSP / rete attuale (verità attuale, 4 file, 31 fiati)

Da `valuta.py`. Le definizioni sono importanti:

- **proposte**: tutti gli eventi generati dal rilevatore (abbinati + ambigui +
  non abbinati);
- **abbinate**: eventi della verità trovati uno-a-uno;
- **mancate**: eventi della verità senza proposta;
- **ambigue**: proposte vicine a un evento della verità ma oltre la tolleranza
  stretta; non entrano nel totale come miss né come FP;
- **non abbinate (FP superiori)**: proposte senza alcun evento della verità.
  Con una verità incompleta questo è un **limite superiore**, non la precisione;
- **errore**: mancate + non abbinate (le ambigue sono riportate a parte).

Vincolo di coerenza: `abbinate + mancate + ambigue = 31` (eventi della verità);
`proposte = abbinate + ambigue + non_abbinate`.

| modo | proposte | abbinate | mancate | ambigue | non abbinate | errore |
|---|---:|---:|---:|---:|---:|---:|
| DSP default | 36 | 21 | 9 | 1 | 14 | 23 |
| DSP sensibilità 1.0 | 54 | 22 | 8 | 1 | 31 | 39 |
| rete stretta | 7 | 5 | 26 | 0 | 2 | 28 |
| rete + proposte larghe | 25 | 15 | 16 | 0 | 10 | 26 |

La rete attuale **non è utilizzabile**: richiamo 16–48%; i non abbinati sono
un limite superiore perché la verità è incompleta.

### 4.3 Respiro-en (MIT), valutazione esplorativa

Modello: 12 MB ONNX, 8 layer Conformer + BiLSTM, input 3×128 mel, output
probabilità per frame da 10 ms. Inferenza CPU su questa macchina:

- 81.4 s di audio: 0.64 s;
- 376.8 s di audio (a blocchi): 1.6 s (**~235× realtime**).

Con soglia 0.5 e segmenti minimi 30 ms, matching uno-a-uno con la verità attuale
(tolleranza 0.25 s o sovrapposizione). Le proposte non abbinate non sono
falsi positivi dimostrati: la verità è incompleta.

| file | verità | proposte | abbinate | mancate | non abbinate |
|---|---:|---:|---:|---:|---:|
| 2209 | 13 | 19 | 12 | 1 | 7 |
| 1919 | 3 | 5 | 1 | 2 | 4 |
| 1921 | 6 | 5 | 3 | 3 | 2 |
| 1922 | 9 | 13 | 7 | 2 | 6 |
| **totale** | **31** | **42** | **23** | **8** | **19** |

Richiamo 23/31 = 74.2%. Su 1919 i tre eventi della verità sono punti
approssimati; Respiro-en trova eventi a 6.73–7.13, 14.83–15.27, 17.85–17.99,
cioè **più vicino ai punti veri di quanto sembri con la tolleranza usata**.
Serve una verità rifatta, non una nuova rete.

Sul file lungo `u87 e gli altri.wav` (nessuna verità): 79 eventi, 12.6/min,
durata mediana 380 ms. Il DSP dava 11.3/min, mediana 121 ms; la rete larga
20.5/min. Il dato è plausibile ma **non dimostra precisione**.

### 4.4 Unione dei candidati (DSP + Respiro-en)

Stesse definizioni della sezione 4.2. L'unione è un'unione di **proposte**: il
numero di abbinate può crescere, ma crescono anche i non abbinati.

| combinazione | proposte | abbinate/31 | mancate | non abbinate | richiamo |
|---|---:|---:|---:|---:|---:|
| DSP | 36 | 21 | 9 | 15 | 67.7% |
| rete stretta | 7 | 5 | 26 | 2 | 16.1% |
| Respiro-en | 42 | 23 | 8 | 19 | 74.2% |
| DSP + Respiro-en | 55 | 24 | 7 | 31 | 77.4% |
| rete + Respiro-en | 43 | 25 | 6 | 18 | **80.6%** |

L'unione migliora il richiamo, ma aggiunge candidati: senza verità completa
non si può scegliere la soglia. È comunque la prova che **Respiro-en e DSP
sbagliano in punti diversi**: la strada giusta è una fusione, non un vincolo
del DSP sul modello.

### 4.5 Patch Fase 1 / Fase 2

- Fase 1: correzioni reali e utili (errori CLI, profili, precedenza soglie,
  regioni vuote, disable taglio legacy). Test solo Linux; nessuna prova REAPER.
- Fase 2: `safe_edit.lua` è il contributo più importante (ownership, preflight,
  undo). Limiti dichiarati: split senza crossfade, ownership in memoria,
  export/addestramento sospesi, test solo su mock.
- **Verdetto:** prendere le idee (ownership, preflight, undo unico, niente
  azioni globali) e **riscrivere il meccanismo di attenuazione**. Non applicare
  la patch cumulativa in produzione.

---

## 5. Che cosa conservare, sostituire, archiviare

### Conservare (con adattamenti)

- `core/dsp/frame_features.*`, `click_detector.*`, `resampler.*`,
  `silence_gate.*`: DSP maturo e testato.
- `core/detect/segment_features.*`, `candidates.*`: feature unificate e
  candidati larghi.
- `core/edit/wav_io.*`, `region_editor.*`: I/O e curva di guadagno, utili per
  la CLI di verifica e per l'editor interno.
- `core/model/model_profile.*` come idea, da rifare come manifest JSON.
- `reaper_lua/BreathClick_Diagnostica.lua` come idea (versioni, percorsi).
- `deploy_reaper.ps1` come base per il deploy.
- `AI_Fiati/strumenti/valuta.py` + `verita.py`: base dell'evaluator, da
  riscrivere con verità per registrazione e split espliciti.
- Dataset, annotazioni, pesi, WAV: **intoccabili**, restano dove sono.

### Sostituire

- `core/detect/offline_analyzer.cpp`: nuova pipeline a candidati indipendenti
  (Respiro-en + DSP + fusione), non il modello 14→1.
- `cli/main.cpp`: nuovo contratto JSON, job asincroni, nessun output accanto
  ai WAV, nessun percorso cablato.
- `reaper_lua/BreathClick_Main.lua` e `lib.lua`: nuovo pannello e nuovo motore
  di editing, non patch incrementali.
- `editor/`: base per BreathClick Studio. Recuperabili `PeakCache`,
  `WaveformView` (disegno, zoom, selezione, regioni, gain curve) e
  `AudioPlayer` (waveOut); la shell `editor_window.*` è troppo accoppiata al
  vecchio documento e va riscritta. Vedi Appendice A.4 dell'architettura.
- `models/addestrato`, `models/base`: ritirati; nuovo modello generale +
  profili personali con validazione.
- `installer/`, `scripts/build_installer_exe.ps1`: riscritti per un payload
  senza Python/CMake/Visual Studio.
- `docs/ARCHITETTURA.md`: sostituito.

### Archiviare (non cancellare)

- VST3/estensione e SDK già in `da_eliminare` (fuori perimetro);
- vecchia shell `editor_window.*` se il refactor costa più della riscrittura,
  conservando però waveform/player;
- vecchi script Lua pericolosi (`Dimezza`, `Taglia`, `Pulisci` legacy);
- vecchi documenti e pacchetti 3.0;
- al momento del passaggio finale, il vecchio `core/cli/editor/reaper_lua`
  andrà in `da_eliminare/riordino_<data>/` con README di ripristino.

---

## 6. Licenze (verificate)

| Componente | Licenza | Uso previsto |
|---|---|---|
| Respiro-en (modello e codice) | **MIT** (GitHub `ydqmkkx/Respiro-en`) | modello generale, ridistribuibile con notice |
| ONNX Runtime | **MIT** (Microsoft) | runtime CPU, ridistribuibile con notice |
| kissfft | **BSD-3-Clause** (in `third_party/kissfft/COPYING`) | FFT, già compilato dai sorgenti |
| ReaImGui | **LGPL-3.0** (cfillion) | NON viene incluso: l'utente lo installa con ReaPack |
| iZotope RX Breath Control / De-click | proprietaria | **non includere**; solo confronto locale dell'utente |
| CMake, Visual Studio | strumenti di build | non distribuiti |
| Python / PyTorch / librosa | ricerca locale | **non distribuiti** |

Respiro-en è stato addestrato su LibriTTS-R (corpus pubblico, licenza CC BY 4.0
per il dataset; il modello è MIT). Il notice MIT deve accompagnare il modello.

---

## 7. Cosa non è verificato (e non va dichiarato)

- Nessuna prova acustica: non ho ascoltato i WAV e non posso farlo.
- Nessuna prova REAPER reale: analisi, anteprima, attenuazione, undo, fade,
  ripple, auto-crossfade, take offset, più tracce.
- Nessuna prova su Windows pulito senza Visual Studio/CMake/Python.
- Nessuna prova di installazione su una macchina di un collega.
- I falsi positivi misurati sono un **limite superiore**, non la precisione.
- Il richiamo del 74–80% non è il richiamo vero: dipende da una verità
  incompleta e da tolleranze scelte a mano.
- Il modello Respiro-en non è stato valutato su voci italiane con verità
  completa; i numeri sopra sono un segnale, non una conclusione.
- La VST3 iZotope non è stata usata come baseline (non è integrabile nella
  pipeline offline e non è distribuibile).

---

## 8. Indicazioni per la proposta

La proposta (`NEXT_ARCHITETTURA.md`) parte da questi vincoli:

1. prima il **motore di editing sicuro**, poi l'AI;
2. prima la **valutazione**, poi il modello;
3. il modello generale non deve dipendere dai candidati DSP;
4. nessun percorso cablato, nessun Python per l'utente finale;
5. ogni affermazione deve avere un numero misurato su audio escluso;
6. ciò che non si può verificare qui va dichiarato e collaudato a mano.
