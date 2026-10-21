# Modelli

## Attivo

`generale/` contiene il modello Respiro-en dinamico usato da BreathClick
Studio:

- `respiro-en-dinamico.onnx`
- `respiro-en-dinamico.onnx.data`
- `manifest_respiro-en.json` (hash e dimensioni)
- `ATTRIBUZIONE.txt`, `LEGGIMI_respiro-en.md`

Il modello e il file `.data` sono esclusi da Git e vengono inclusi nel
pacchetto `dist/`.

## Protetti / storici

`base/`, `addestrato/` ed `esempio_trattato/` sono profili storici di
BreathClick AI Reducer, usati dai test dell'editor. Non sono modelli attivi
di BreathClick Studio, ma sono dati protetti: non vanno spostati, cancellati
né sovrascritti senza autorizzazione. La build li copia in
`build/bin/Release/models/` esclusivamente per i test.

Dataset, annotazioni, pesi e checkpoint di training vivono in
`AI_Fiati/_lavoro/modello/` e non fanno parte del repository.
