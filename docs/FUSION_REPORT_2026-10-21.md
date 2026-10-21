# Report fusione DSP + Respiro-en

Nessuna soglia modificata; report di sola osservazione, non un tuning.

## 1919
- AI/fusione render identici: True
- sorgenti fusione: {'ai': 2, 'shared': 2}
- contributo esclusivo DSP: 0

## 2209
- AI/fusione render identici: True
- sorgenti fusione: {'ai': 6, 'shared': 11}
- contributo esclusivo DSP: 0
- verità: 13 respiri
  - dsp: TP 12, FP 5, FN 1
  - ai: TP 11, FP 6, FN 2
  - fusion: TP 11, FP 6, FN 2

## 1921
- AI/fusione render identici: True
- sorgenti fusione: {'ai': 2, 'shared': 3}
- contributo esclusivo DSP: 0
- verità: 6 respiri
  - dsp: TP 1, FP 3, FN 5
  - ai: TP 3, FP 2, FN 3
  - fusion: TP 3, FP 2, FN 3

## 1922
- AI/fusione render identici: True
- sorgenti fusione: {'ai': 6, 'shared': 5}
- contributo esclusivo DSP: 0
- verità: 9 respiri
  - dsp: TP 2, FP 10, FN 7
  - ai: TP 7, FP 4, FN 2
  - fusion: TP 7, FP 4, FN 2


## Conclusione

Su queste quattro copie la fusione conservativa non ha accettato alcun
contributo esclusivo del DSP: i render AI e fusione sono byte-identici.
La fusione quindi **non e' superiore ad AI** su questo materiale e non va
presentata come tale. Resta una modalita sperimentale, con provenienza
tracciata per evento e motivo di esclusione; la decisione editoriale resta
dell'utente. Non sono state cambiate soglie per forzare un contributo.

La valutazione sulle finestre annotate (2209/1921/1922) e' indicativa: i
confini dell'annotazione non coincidono necessariamente con quelli del
modello; non e' una certificazione di precision/recall.
