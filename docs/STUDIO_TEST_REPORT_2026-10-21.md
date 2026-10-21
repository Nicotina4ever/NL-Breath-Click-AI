# BreathClick Studio — report test autonomi (21/10/2026)

Cartella isolata: `AI_Fiati/_lavoro/breathclick_studio/2026-10-21/`.
Gli input sono copie di `materiale_flat`; gli originali non sono stati toccati.
Nessun REAPER, nessun driver ASIO, nessun plugin VST.

## Test automatici

```text
ctest -C Release
14/14 PASS (4 test BreathClick Studio + 10 test preesistenti)
```

- `bc_studio_cli selftest` — 3 respiri sintetici, −12,00 dB, fuori 0,000 dB.
- `bc_studio_cli session-selftest` — sessione schema 2, regioni, correzioni,
  eventi con modalità/approvazione.
- `test_studio_pipeline.py` — PCM16 mono, PCM24 stereo, float32 stereo,
  hash originale invariato, runtime ONNX caricato.
- `test_edit_engine.py` — tagli multipli, dimezza 50%, TimeMap, marker e
  regioni, crossfade/raccordo, evento fuori limiti, sovrapposizione rifiutata,
  chunk BWF, hash originale invariato.

## Conteggi eventi (riferimento audit, non verità completa)

| file | riferimento | DSP | Respiro-en | fusione |
|---|---:|---:|---:|---:|
| 2209 | 13 | 17 | 17 | 17 |
| 1919 | 3 | 3 | 4 | 4 |
| 1921 | 6 | 4 | 5 | 5 |
| 1922 | 9 | 12 | 11 | 11 |

La fusione ora è conservativa: un candidato solo-DSP entra solo se Respiro-en
ha una probabilità minima nello stesso intervallo. Sul 1919 il falso evento
di parlato a 00:10.036 non compare più nella fusione.

Nessuna precisione/recall dichiarata: la verità è parziale e i confini dei
marker non sono quelli reali.

## Attenuazione misurata su 1919

Parametri: −12 dB, fade 15 ms.

| evento | prima dBFS | dopo dBFS | delta |
|---|---:|---:|---:|
| 6,715–7,150 s | −43,92 | −55,92 | −12,00 |
| 14,815–15,280 s | −40,75 | −52,75 | −12,00 |
| 2,675–3,610 s | −66,85 | −78,85 | −12,00 |
| 18,815–19,220 s | −62,55 | −74,55 | −12,00 |

Scostamento fuori dagli intervalli: medio 0,000 dB, massimo 0,000 dB.
L'originale 1919 conserva hash `2C63463B...65E77`.

## Taglia e Dimezza su 1919

| modalità | frame originali | frame editati | rimossi | durata |
|---|---:|---:|---:|---:|
| Attenua | 986.999 | 986.999 | 0 | 20,5625 s |
| Taglia | 986.999 | 969.575 | 17.424 | 20,1995 s |
| Dimezza 50% | 986.999 | 978.287 | 8.712 | 20,3810 s |

Il dimezzamento conserva la metà centrale di ciascun respiro. I report
`.edit.json` contengono la TimeMap completa. L'hash del WAV sorgente non è
cambiato in nessuna delle tre prove.

## Revisione GUI

Sequenza verificata con automazione Win32 sul file 1919:

1. Analizza DSP → 3 regioni proposte, `approvati: 0/3`, audio non modificato.
2. Evento successivo → Conferma sui tre eventi → `approvati: 3/3`.
3. Modalità Taglia, Dimezza 50%, Attenua assegnate ai tre eventi.
4. Anteprima → durata 20,562 → 20,371 s, 0,192 s rimossi, 3 interventi.

L'anteprima non cambia il documento; l'ascolto ELABORATO usa il buffer di
anteprima. L'esportazione scrive una copia nuova e il report `.edit.json`.

## Metadati BWF

WAV sintetico con chunk `bext` da 602 byte: dopo un taglio il file di uscita
contiene ancora `bext` con gli stessi byte iniziali. Hash del sorgente
invariato.

## Piano e TimeMap

- Formato piano: `schema: 2`, eventi con `approved`, `mode`,
  `keep_fraction`, `fade_ms`, e marker/regioni.
- Intervalli di timeline validati prima della scrittura; sovrapposizioni
  rifiutate; eventi fuori dai limiti scartati e riportati.
- Le operazioni di timeline sono applicate da destra a sinistra.
- TimeMap: segmenti originali/editati; marker dentro un taglio vengono
  agganciati al bordo e annotati `[dentro taglio]`.

## Batch

`bc_studio_cli batch input --out-dir output --detector fusion` su 4 file reali
a 48 kHz + 1 stress test a 16 kHz: 5/5 elaborati, report per file e batch,
nessun originale modificato. Il batch usa l'attenuazione; Taglia/Dimezza sono
nel flusso singolo e nella CLI `edit`/piano.

## Ascolto A/B

- `ascolto_ab/` — DSP, Respiro-en e fusione conservativa.
- `ascolto_modalita/` — A/Taglia/Dimezza per 1919 e 2209.
- Istruzioni in `ASCOLTA.txt` e `ASCOLTA_MODALITA.txt`.
- La qualità percepita non è dichiarata verificata: serve ascolto umano.

## Limiti

- Nessun installer e nessun test su macchina pulita.
- Il raccordo di Taglia/Dimezza è una rampa fade-out/fade-in, non un
  overlap-add con campioni sovrapposti: da giudicare in ascolto.
- Respiro-en è un modello inglese; sull'italiano non è dichiarato generale.
- La fusione non è calibrata e non è una misura di precisione.
- La GUI non ha una lista file nella schermata principale; il batch ha la
  sua finestra con elenco/stato/progresso.
- Marker e regioni sono nel motore/TimeMap, non ancora nella GUI.
- REAPER P1 è congelato sul branch `reaper-p1-congelato-2026-10-21`.
