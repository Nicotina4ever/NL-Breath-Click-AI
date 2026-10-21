# BreathClick Studio — report test autonomi (21/10/2026)

Cartella isolata: `AI_Fiati/_lavoro/breathclick_studio/2026-10-21/`.
Gli input sono copie di `materiale_flat`; gli originali non sono stati toccati.
Nessun REAPER, nessun driver ASIO, nessun plugin VST.

## Test automatici

```text
ctest -C Release
16/16 PASS (6 test BreathClick Studio + 10 test preesistenti)
```

- `bc_studio_cli selftest` — 3 respiri sintetici, −12,00 dB, fuori 0,000 dB.
- `bc_studio_cli session-selftest` — sessione schema 2, regioni, correzioni,
  eventi con modalità/approvazione.
- `test_studio_pipeline.py` — PCM16 mono, PCM24 stereo, float32 stereo,
  hash originale invariato, runtime ONNX caricato.
- `test_edit_engine.py` — tagli multipli, dimezza 25/50/75, margine di
  sicurezza, respiro corto, TimeMap, marker/regioni, raccordo, evento fuori
  limiti, sovrapposizione rifiutata, chunk BWF/cue, hash originale invariato.
- `test_review_end_to_end.py` — revisione 1919 con rifiuto a 10,036, sessione
  salvata/riletta, tre modalita' esportate, verifica via TimeMap.
- `test_batch_review.py` — coda batch: solo file con piano applicati, gli altri
  restano `da_rivedere`.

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


## Revisione corretta del 1919 (end-to-end)

Comando riproducibile:

```powershell
bc_studio_cli review 1919.wav --reject 10.036 --out-dir review_1919 --detector dsp
```

Il comando analizza, rifiuta esplicitamente l'evento piu' vicino a 10,036 s,
approva gli altri, salva la sessione, la rilegge e genera le tre modalita'.

Risultato:

| modalita' | rifiutato conservato | diff max | rimossi |
|---|---|---:|---:|
| Attenua | si | 0 | 0 |
| Taglia | si | 0 | 12.096 |
| Dimezza 50% | si | 0 | 6.048 |

Il controllo usa la TimeMap: campiona il contenuto originale del respiro
rifiutato, lo mappa nelle coordinate del file tagliato e confronta i campioni;
non confronta gli stessi timecode.

Gli artefatti sono in `review_1919_final/` e
`ascolto_modalita_reviewed/`: sessione, `.plan.json`, `.edit.json` e WAV.
Per il 2209 e' stato fatto lo stesso con rifiuto a 35,424 s e detector fusione.

## Semantica Taglia/Dimezza verificata

Formula: margine `m`, nucleo `C = lunghezza - 2m`; Taglia rimuove `C`;
Dimezza rimuove `round(C * (1-p))` centrale. Con `m=0`, p=25/50/75 la rimozione
e' rispettivamente il 75%, 50%, 25% dell'intervallo. Con margine > 0 i margini
restano intatti. Un respiro piu' breve del margine non viene tagliato.
Il fade non cambia il numero di campioni: modifica solo il guadagno ai bordi.

I test `test_edit_engine.py` coprono 25/50/75, margine 10 ms, respiro corto,
tagli multipli, TimeMap e hash sorgente.

## Conformita' RIFF/WAV

Parser rigoroso su 14 WAV revisionati: RIFF size corretto, padding fisico per
ogni chunk dispari, ordine `fmt -> bext -> junk -> data`, data PCM24 mono
dispari con padding. L'Attenua 1919 misura 2.961.688 byte, come il sorgente.
`cue `, `smpl`, `inst`, `PEAK` vengono scartati perche' contengono offset
campione non piu' validi e il motivo e' nel report; `bext` e `junk` restano.
Dettagli in `docs/WAV_COMPLIANCE_2026-10-21.md`.

## Fusione: provenienza e limite

`docs/FUSION_REPORT_2026-10-21.md` riporta per ogni file le proposte AI,
shared, DSP-only ed escluse. Su 1919/2209/1921/1922 la fusione conservativa
non ha accettato alcun contributo esclusivo DSP: i render AI e fusione sono
byte-identici. La fusione non e' quindi presentata come superiore; resta
sperimentale. La valutazione su 2209/1921/1922 usa le annotazioni complete
disponibili, senza modificare soglie.

## GUI: test distinti dal motore

- Analizza -> 0/3 approvati; audio non modificato.
- Taglia su eventi non approvati -> bloccata (`0 eventi, 3 non approvati`).
- Seleziona tutti + Approva tutti -> 3/3.
- Modalita' di gruppo Taglia -> anteprima 20,562 -> 20,184 s.
- Apertura sessione revisionata (`--session`) -> 2/3 approvati, rifiuto
  conservato.
- Eventi applicati: evidenziazione e conteggio previsti dopo l'esportazione.
- Il salvataggio/riapertura sessione e' verificato dal comando `review` e dal
  test end-to-end; l'export/import GUI usa lo stesso modulo sessioni.

## Limiti residui

- Il raccordo e' ancora una rampa fade-out/fade-in, non un overlap-add; da
  valutare in ascolto.
- La coda batch revisionata e' basata su piani; non c'e' ancora una finestra
  grafica con anteprima file-per-file.
- La fusione coincide con AI sul materiale valutato; non e' una modalita'
  superiore.
- `bext` conserva il TimeReference originale, non rimappato dopo i tagli.
- Nessun installer, nessun test su macchina pulita.
- REAPER P1 resta congelato; nessuna modifica o apertura.


## Separazione decisione / classificazione / training

I piani revisionati non usano piu' `state = confirmed/rejected` come se fosse
una classificazione. Contengono:

- `approved`: decisione editoriale;
- `state`/`classification`: proposta del rilevatore;
- `decision_source = review_harness`: approvazione/rifiuto automatico del test;
- `training_eligible = false`: nessuna etichetta di training.

Il rifiuto 2209 a 35,424 s e' una scelta dimostrativa: il segmento era stato
giudicato tollerabile all'ascolto, non definitivamente falso. La stessa cautela
vale per il 1919 a 10,036 s.

## Riordino 21/10/2026

Il repository attivo e' stato ripulito; legacy, build superate, vecchi ZIP e
report sono nell'archivio esterno `da eliminare/BreathClick/2026-10-21_193323`
con manifest e hash. Dettagli in `docs/RIORDINO_2026-10-21.md`.
