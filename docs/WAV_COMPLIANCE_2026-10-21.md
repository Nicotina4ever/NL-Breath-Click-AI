# Conformita' WAV/BWF — 21/10/2026

Test con parser RIFF rigoroso su tutti i WAV revisionati (14 file):

- RIFF size == dimensione file - 8.
- Ogni chunk dispari ha il byte fisico di padding.
- Il chunk `data` PCM24 mono ha dimensione dispari ed e' seguito dal padding.
- L'ordine dei chunk e' preservato: `fmt `, `bext`, `junk`, `data`.
- Il file Attenua 1919 ha 2.961.688 byte, esattamente come il sorgente; prima
  mancava il byte finale, ora il padding e' presente.
- `bext` e `junk` sono copiati byte per byte.
- Il `bext` conserva il TimeReference originale; non viene rimappato dopo
  Taglia/Dimezza e il report lo dichiara.
- Chunk con riferimenti campione (`cue `, `smpl`, `inst`, `PEAK`) non vengono
  ricopiati ciecamente: sono scartati e riportati in `wav_chunks` nel report
  `.edit.json` con il motivo.
- Il chunk `JUNK` non temporale viene preservato.

Test automatico: `standalone/tests/test_studio_pipeline.py` (PCM16 mono,
PCM24 mono con padding, PCM24 stereo, float32 stereo) e
`standalone/tests/test_edit_engine.py` (bext + junk + cue scartato, parser
rigoroso). Report dati: `docs/WAV_COMPLIANCE_2026-10-21.json`.

