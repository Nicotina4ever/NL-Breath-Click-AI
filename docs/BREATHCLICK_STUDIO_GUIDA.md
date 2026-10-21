# BreathClick Studio — guida operativa (P1 standalone)

Data: 21 ottobre 2026. Questa guida descrive **solo ciò che è stato
realmente costruito e provato**. Non è una dichiarazione di distribuzione
professionale: mancano installer, test su macchina pulita e giudizio d'ascolto.

## 1. Cosa c'è

- `bc_studio.exe` — applicazione Windows con forma d'onda, regioni, ascolto,
  correzioni, esportazione.
- `bc_studio_cli.exe` — pipeline testabile e batch processor.
- Motore condiviso `standalone/studio_engine.cpp`:
  WAV → rilevamento → eventi → attenuazione con fade → nuovo WAV + report.
- Rilevatori: DSP originale, Respiro-en ONNX (modello dinamico) e fusione.
- Formati: WAV PCM 16/24/32 bit, float 32, mono/stereo, WAVE_FORMAT_EXTENSIBLE.
- L'originale non viene mai scritto. L'uscita va in una cartella separata.
- `bc_studio_cli selftest` e `session-selftest` verificano la pipeline e le
  sessioni; `standalone/tests/test_studio_pipeline.py` verifica PCM16 mono,
  PCM24 stereo e float32 stereo, con attenuazione misurata e hash originale.

## 2. Avvio rapido

Aprire `bc_studio.exe` con un WAV:

```powershell
.\bc_studio.exe "C:\percorso\take.wav"
```

La finestra mostra la forma d'onda. Dal menu:

- **Rilevamento → Metodo** sceglie DSP, Respiro-en o fusione.
- **Rilevamento → Analizza** popola le regioni.
- **Rilevamento → Attenuazione e fade...** imposta dB e fade.
- **Regione → Conferma/Rifiuta respiro**, **Aggiungi regione sulla selezione**.
- Trascinando i bordi delle regioni si correggono i confini.
- **Vista → Ascolta ORIGINALE / ELABORATO** per l'A/B.
- **File → Esporta audio corretto...** scrive una nuova copia WAV e un
  report `.report.json`/`.report.txt` accanto alla copia.
- **File → Salva/Apri sessione...** conserva regioni, correzioni, fade e dB.
- **File → Elabora cartella in batch...** apre la finestra con elenco file,
  stato e barra di avanzamento; l'uscita va in `breathclick_out` dentro la
  cartella scelta.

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
| 2209 | 13 | 17 | 17 | 23 |
| 1919 | 3 | 3 | 4 | 5 |
| 1921 | 6 | 4 | 5 | 6 |
| 1922 | 9 | 12 | 11 | 18 |

La “verità di riferimento” viene dall'audit, non è una verità completa; i
numeri non sono precision/recall. La fusione è volutamente un'unione e
produce più candidati.

Su 1919, con attenuazione −12 dB e fade 15 ms, i tre eventi DSP misurano
−12,00 dB al centro e 0,000 dB di scostamento fuori dagli intervalli.
Le stesse misure valgono per le copie AI/fusione (4 e 5 eventi).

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
- La fusione non è calibrata: unione DSP+AI, può sovra-rilevare.
- Respiro-en è addestrato su LibriTTS-R inglese; sull'italiano non è
  dichiarato generale. Le soglie 0.064/20 frame sono quelle documentate.
- Il rilevatore DSP non è stato riprogettato; sui file a 16 kHz può produrre
  molti falsi positivi rispetto ai 48 kHz.
- La GUI non mostra ancora una lista file integrata nella schermata
  principale: il batch ha la sua finestra con elenco/stato/progresso.
- Non è implementata la fusione con un modello personale né il training.
- Il lavoro REAPER P1 è congelato sul branch locale
  `reaper-p1-congelato-2026-10-21`; non è stato modificato in questa fase.

## 8. Riproduzione test

```powershell
cd K:\AI\Auto_Editing\AI_BreathClick\build
..\cmake-3.28.6-windows-x86_64\bin\ctest.exe -C Release -R bc_studio --output-on-failure
```

oppure:

```powershell
build\bin\Release\bc_studio_cli.exe selftest
build\bin\Release\bc_studio_cli.exe session-selftest
K:\AI\Auto_Editing\python_win\python.exe standalone\tests\test_studio_pipeline.py
```
