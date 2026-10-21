# BreathClick Studio — report test autonomi (21/10/2026)

Cartella isolata: `AI_Fiati/_lavoro/breathclick_studio/2026-10-21/`.
Gli input sono copie di `materiale_flat`; gli originali non sono stati toccati.
Nessun REAPER, nessun driver ASIO, nessun plugin VST.

## Build e test automatici

- `bc_studio_cli selftest` — PASS (3 respiri sintetici, −12,00 dB, fuori 0,000 dB)
- `bc_studio_cli session-selftest` — PASS
- `ctest -C Release -R bc_studio` — 3/3 PASS
- `standalone/tests/test_studio_pipeline.py` — PCM16 mono, PCM24 stereo,
  float32 stereo: tutti PASS, −12 dB, fuori 0,000 dB, hash originale invariato.

## File di input (copie isolate)

| file | byte | SHA-256 |
|---|---:|---|
| 1919.wav | 2.961.688 | `2C63463B40748623AC30E9D703D759DBA95857ACE7D7105D14620ECF47B65E77` |
| 01-261013_2209.wav | 11.726.104 | `16E723AAFDD9742298CFA553A006E439E905C4E9D01DFF1CD3D6BD052DE1C620` |
| 01-261015_1921.wav | 4.731.160 | `623A4801816E44DCE20D8C4F12BEB3631A63BB677B5CD1C1CE47718F639B4D87` |
| 01-261015_1922.wav | 9.941.272 | `C9DE782B056B9834C7D888F51A3FA8A2F771F35228963827F033C8F084D18968` |

## Conteggi eventi (riferimento audit, non verità completa)

| file | riferimento | DSP | Respiro-en | fusione |
|---|---:|---:|---:|---:|
| 2209 | 13 | 17 | 17 | 23 |
| 1919 | 3 | 3 | 4 | 5 |
| 1921 | 6 | 4 | 5 | 6 |
| 1922 | 9 | 12 | 11 | 18 |

Nessuna precisione/recall dichiarata: la verità è parziale e i confini dei
marker non sono quelli reali. La fusione è un'unione e sovra-rileva.

## Attenuazione misurata su 1919

Parametri: −12 dB, fade 15 ms.

| evento | prima dBFS | dopo dBFS | delta |
|---|---:|---:|---:|
| 6,715–7,150 s | −43,92 | −55,92 | −12,00 |
| 14,815–15,280 s | −40,75 | −52,75 | −12,00 |
| 2,675–3,610 s | −66,85 | −78,85 | −12,00 |
| 18,815–19,220 s | −62,55 | −74,55 | −12,00 |

Scostamento fuori dagli intervalli: medio 0,000 dB, massimo 0,000 dB.
Il file originale 1919 ha hash identico prima/dopo (`2C6346...`).

## Batch reale

`bc_studio_cli batch input --out-dir output_fusion_batch2 --detector fusion`
ha elaborato 4 file WAV originali a 48 kHz (più una copia 16 kHz usata come
stress test), scrivendo copie e report. Ogni file ha prodotto un WAV nuovo;
gli originali non sono stati modificati. Report batch:
`batch_fusion_report2.json`.

## Modello

`models/generale/respiro-en-dinamico.onnx` (1.433.857 byte, SHA-256
`01209E6D6D105EF8ED379ED42CFA76AEAA31E19BCC30087470FC5515BEB0A1B1`), dati esterni 11.666.432 byte (`8E01A8F836B4A3B4F7E0856D9B43E287511821B4CAFE7F76BF83521BE36ECD27`), licenza MIT, sorgente HuggingFace
`ydqmkkx/respiro-en`. Runtime CPU `onnxruntime.dll`; nessuna GPU richiesta.
Hash completi nel manifest del modello.

## Ascolto A/B

`ascolto_ab/` contiene, per 1919 e 2209:

- `_A_originale.wav`
- `_B_dsp.wav`
- `_B_ai.wav`
- `_B_fusion.wav`

Istruzioni in `ascolto_ab/ASCOLTA.txt`, hash in `manifest_ascolto.json`.
La qualità percepita **non è dichiarata verificata**: serve ascolto umano.

## Limiti

- Nessun installer e nessun test su macchina pulita.
- Respiro-en è un modello inglese; sull'italiano non è dichiarato generale.
- La fusione non è calibrata.
- La GUI non ha una lista file integrata nella schermata principale; il
  batch ha una finestra con elenco, stato e progresso.
- REAPER P1 è congelato sul branch `reaper-p1-congelato-2026-10-21`.

