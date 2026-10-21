# BreathClick Studio — guida operativa (P1 standalone)

Data: 21 ottobre 2026. Questa guida descrive **solo ciò che è stato
realmente costruito e provato**. Non è una dichiarazione di distribuzione
professionale: mancano installer, test su macchina pulita e giudizio d'ascolto.

## 1. Cosa c'è

- `bc_studio.exe` — applicazione Windows con forma d'onda, regioni, ascolto,
  correzioni, esportazione.
- `bc_studio_cli.exe` — pipeline testabile e batch processor.
- Motore condiviso `standalone/studio_engine.cpp`:
  WAV → rilevamento → revisione → piano (Attenua/Taglia/Dimezza) → nuovo WAV
  + report e TimeMap.
- Rilevatori: DSP originale, Respiro-en ONNX (modello dinamico) e fusione.
- Formati: WAV PCM 16/24/32 bit, float 32, mono/stereo, WAVE_FORMAT_EXTENSIBLE.
- L'originale non viene mai scritto. L'uscita va in una cartella separata.
- `bc_studio_cli selftest` e `session-selftest` verificano la pipeline e le
  sessioni; `standalone/tests/test_studio_pipeline.py` verifica PCM16 mono,
  PCM24 stereo e float32 stereo, con attenuazione misurata e hash originale.

## 1.1 Revisione obbligatoria e modalità

Dopo **Analizza** gli eventi sono proposti ma **non approvati**: non modificano
l'audio e non entrano nel piano. La barra di stato mostra `approvati: 0/N`.
Con **evento successivo/precedente**, **Conferma/Rifiuta**, **Aggiungi** e
**Ascolta l'evento** si revisiona tutto. Solo gli eventi approvati entrano nel
piano.

Tre modalità per evento:

- **Attenua**: −12 dB (configurabile), fade 15 ms (configurabile), durata
  invariata.
- **Taglia**: rimuove il nucleo dell'intervallo approvato e raccorda i bordi
  con una rampa di fade; la timeline si accorcia.
- **Dimezza**: conserva una percentuale configurabile del nucleo tagliabile,
  rimuovendo la parte centrale.

Semantica esatta (sample rate SR):

- `lunghezza = end - start`
- `margine = min(round(margin_ms * SR / 1000), lunghezza / 2)`
- `nucleo = lunghezza - 2 * margine`
- **Taglia** rimuove `nucleo` campioni; **Dimezza** rimuove
  `round(nucleo * (1 - percentuale))` campioni centrali.
- La percentuale e' quindi la frazione del **nucleo tagliabile** che resta,
  non la frazione dell'intero respiro e non include i margini.
- Con margine 0: Taglia rimuove l'intero intervallo; Dimezza 50% ne rimuove
  esattamente la meta'. Con margine > 0 i margini restano sempre.
- Se `nucleo <= 0` l'evento non viene tagliato e viene riportato.
- Il fade non aggiunge ne' toglie campioni: modifica solo il guadagno dei
  campioni conservati vicino alla giunzione. Il report dichiara
  `fade_frames` e la TimeMap descrive i campioni conservati.

La GUI offre 25%, 50%, 75% e un valore libero. Le tre modalita' sono
applicabili al singolo evento o a tutti gli eventi selezionati.

### Decisione, classificazione, training

Sono tre concetti separati e non vanno confusi:

- `approved` = decisione editoriale dell'utente sull'intervento audio;
- `state`/`classification` = cosa ha proposto il rilevatore;
- `decision_source` = `user`, `review_harness` o `automatic`;
- `training_eligible` = idoneità a un dataset di training.

Il comando `review` (e i suoi A/B) è un test: imposta
`decision_source = review_harness` e `training_eligible = false`. Non
trasforma le approvazioni simulate in etichette umane. Il rifiuto 2209 a
35,424 s e quello 1919 a 10,036 s sono scelte dimostrative, non verità
definitive; il 2209 era tollerabile all'ascolto.

Il piano è versionato (`schema: 2`) e contiene eventi approvati, intervalli
originali, modalità, percentuale, fade, durata eliminata e marker/regioni
simulati. La **TimeMap** descrive la corrispondenza originale → editato.
Tagli e dimezzamenti sono validati prima della scrittura e applicati da destra
a sinistra. Eventi sovrapposti vengono rifiutati; eventi fuori dai limiti
vengono scartati e riportati.

**Anteprima del risultato** calcola il piano senza toccare il documento;
**Ascolta ELABORATO** riproduce l'anteprima. **Applica ed esporta** scrive una
copia nuova e il report `.edit.json`. L'originale non può essere sovrascritto.

I chunk BWF (`bext`) e gli altri chunk non-fmt/data del WAV sorgente vengono
ricopiati nel file di uscita, con padding RIFF corretto per i chunk dispari e
ordine preservato. `cue `, `smpl`, `inst` e `PEAK` vengono scartati perche'
contengono offset campione non piu' validi e sono elencati nel report; `bext`
resta byte per byte ma il suo TimeReference non viene rimappato.

## 1.2 Batch revisionato

`File -> Batch con piani revisionati...` applica solo i `.plan.json` presenti
nella cartella piani. Un WAV senza piano non viene analizzato ne' tagliato:
resta `da_rivedere`. Il comando CLI equivalente e':

```powershell
bc_studio_cli batch-review C:\registrazioni --out-dir out --plans C:\piani
```

La fusione e' sperimentale: sul materiale valutato (1919/2209/1921/1922) non
ha accettato alcun contributo esclusivo DSP e i render sono identici ad AI.
Non e' presentata come superiore; la provenienza e' nel report
`docs/FUSION_REPORT_2026-10-21.md`.

## 2. Avvio rapido

Aprire `bc_studio.exe` con un WAV:

```powershell
.\bc_studio.exe "C:\percorso\take.wav"
```

La finestra mostra la forma d'onda. Dal menu:

- **Rilevamento → Metodo** sceglie DSP, Respiro-en o fusione (la fusione e'
  sperimentale: sul materiale valutato coincide con AI).
- **Rilevamento → Analizza** popola le regioni.
- **Rilevamento → Attenuazione e fade...** imposta dB e fade.
- **Regione → Conferma/Rifiuta respiro**, **Aggiungi regione sulla selezione**.
- Trascinando i bordi delle regioni si correggono i confini.
- **Vista → Ascolta ORIGINALE / ELABORATO** per l'A/B.
- **File → Esporta audio corretto...** scrive una nuova copia WAV, il report
  `.edit.json` e il piano condivisibile `.plan.json` accanto alla copia.
- **File → Salva/Apri sessione...** conserva regioni, correzioni, fade, dB,
  modalita' e stato di approvazione. `bc_studio.exe --session <file>` riapre
  una sessione direttamente.
- **Rilevamento → Esporta piano versionato...** scrive il `.plan.json`
  condivisibile senza esportare l'audio.
- **File → Elabora cartella in batch...** apre la finestra con elenco file,
  stato e barra di avanzamento; l'uscita va in `breathclick_out` dentro la
  cartella scelta. Questo batch classico usa l'attenuazione.
- **File → Batch con piani revisionati...** richiede una cartella di
  `.plan.json` revisionati e applica solo quelli; i file senza piano restano
  `da_rivedere` e non vengono toccati. Il comando CLI equivalente e'
  `batch-review`.

## 3. CLI

```powershell
# analisi di un file, report JSON
bc_studio_cli analyze take.wav --detector dsp --json take.analysis.json

# nuova copia attenuata
bc_studio_cli process take.wav --out-dir out --reduction-db -12 --fade-ms 15

# Respiro-en indipendente
bc_studio_cli process take.wav --out-dir out --detector ai --reduction-db -12

# fusione DSP + Respiro-en
bc_studio_cli process take.wav --out-dir out --detector fusion

# batch ricorsivo
bc_studio_cli batch C:\registrazioni --out-dir C:\registrazioni\pulite \
  --detector fusion --batch-report C:\registrazioni\batch.json

# piano versionato e applicazione
bc_studio_cli plan take.wav --out take.plan.json
bc_studio_cli edit take.wav --out-dir out --plan take.plan.json

# modalità singola su tutti gli eventi rilevati
bc_studio_cli edit take.wav --out-dir out --mode attenuate --reduction-db -12
bc_studio_cli edit take.wav --out-dir out --mode cut --fade-ms 15
bc_studio_cli edit take.wav --out-dir out --mode halve --keep-fraction 0.5
```

Report per file: `<nome>_breathclick.wav.report.json` e `.report.txt`.
Contengono hash SHA-256 di input/output, formato, tempi, parametri, dB misurati
al centro di ogni evento e scostamento fuori dagli intervalli.

## 4. Formato degli eventi e correzioni

`Event` ha inizio/fine in campioni, score, `enabled` e stato
(`proposed`, `ai`, `confirmed`, `rejected`, `manual`). La sessione è JSON
versionato (`schema: 1`) con regioni, correzioni, fade, dB e sorgente.
Le decisioni vengono registrate solo quando l'utente conferma, rifiuta o
aggiunge; i candidati ignorati non diventano negativi.

## 5. Risultati misurati sul materiale flat

Su copie isolate di `materiale_flat` (cartella di lavoro
`AI_Fiati/_lavoro/breathclick_studio/2026-10-21/`):

| file | verità di riferimento | DSP | Respiro-en | fusione |
|---|---:|---:|---:|---:|
| 2209 | 13 | 17 | 17 | 17 |
| 1919 | 3 | 3 | 4 | 4 |
| 1921 | 6 | 4 | 5 | 5 |
| 1922 | 9 | 12 | 11 | 11 |

La “verità di riferimento” viene dall'audit, non è una verità completa; i
numeri non sono precision/recall. La fusione è conservativa: un candidato solo-DSP entra solo se Respiro-en ha
una probabilità minima nello stesso intervallo; sul 1919 il parlato a
00:10.036 non è più incluso. Su 2209 il segmento intorno a 35,424 s resta un
candidato AI/fusione: nell'A/B automatico viene attenuato, ma la revisione può
rifiutarlo; non è una verità e non viene usato per addestrare.

Su 1919, con attenuazione −12 dB e fade 15 ms, i tre eventi DSP misurano
−12,00 dB al centro e 0,000 dB di scostamento fuori dagli intervalli.
Le stesse misure valgono per le copie AI/fusione (4 e 4 eventi).

## 6. Modello Respiro-en

`models/generale/respiro-en-dinamico.onnx` (+ `.data`), MIT, autori Dong Yang,
Tomoki Koriyama, Yuki Saito, paper INTERSPEECH 2024, sorgente
`https://huggingface.co/ydqmkkx/respiro-en`. Hash e byte sono nel manifest
`manifest_respiro-en.json`. Runtime: `onnxruntime.dll` CPU, accanto
all'eseguibile. La feature extraction C++ è stata confrontata con
`modules.py` (mel 128 bande, ZCR, VMS): ZCR identico, mel entro rumore
numerico, probabilità coerenti.

## 7. Limiti attuali

- La qualità percepita non è verificata: servono ascolto umano e giudizio.
- Non c'è installer né verifica su macchina pulita.
- La fusione è conservativa ma non calibrata: non è una misura di precisione.
- Respiro-en è addestrato su LibriTTS-R inglese; sull'italiano non è
  dichiarato generale. Le soglie 0.064/20 frame sono quelle documentate.
- Il rilevatore DSP non è stato riprogettato; sui file a 16 kHz può produrre
  molti falsi positivi rispetto ai 48 kHz.
- La GUI non mostra ancora una lista file integrata nella schermata
  principale: il batch ha la sua finestra con elenco/stato/progresso.
- Il batch classico usa l'attenuazione; il batch revisionato applica piani
  che possono contenere Attenua/Taglia/Dimezza. Non esiste ancora una coda
  grafica con anteprima per singolo file: i piani vanno preparati nel flusso
  singolo.
- Il raccordo di Taglia/Dimezza è una rampa fade-out/fade-in, non un
  overlap-add con campioni sovrapposti; va giudicato in ascolto.
- Marker e regioni sono supportati dal motore/TimeMap e dai test, ma la GUI
  non li gestisce ancora: l'integrazione REAPER userà il piano.
- Non è implementata la fusione con un modello personale né il training.
- Il lavoro REAPER P1 è congelato sul branch locale
  `reaper-p1-congelato-2026-10-21`; non è stato modificato in questa fase.

## 8. Riproduzione test

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick\build
..\tools\cmake-3.28.6-windows-x86_64\bin\ctest.exe -C Release -R bc_studio --output-on-failure
```

`ctest -C Release` esegue 16 test (6 BreathClick Studio + 10 preesistenti).
In alternativa:

```powershell
build\bin\Release\bc_studio_cli.exe selftest
build\bin\Release\bc_studio_cli.exe session-selftest
K:\AI\Auto_Editing\python_win\python.exe standalone\tests\test_studio_pipeline.py
```
