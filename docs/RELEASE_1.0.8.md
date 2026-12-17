# NL Breath Click Studio 1.0.8 — etichette plosive/clipping e unificazione

Rilascio di rifinitura: le classificazioni `plosive` e `clipping` hanno ora
etichette e colori dedicati in entrambe le interfacce, e il repository pubblico
(`main`) mostra lo stato reale della release.

## Standalone

- **Plosive**: titolo "Plosiva - da verificare / selezionata" nel pannello
  regione e colore dedicato (giallo) sulla waveform.
- **Clipping**: titolo "Clipping - regione al full scale" (già presente) con
  colore arancio dedicato.
- Flusso invariato: importa → analizza → seleziona → applica, anteprima sulla
  timeline, profilo auto-ricaricato, rilevamento clipping e plosive.

## Pannello REAPER

- Lista eventi: etichette `Clipping` e `Plosiva` dedicate (prima cadevano su
  "Click" generico).
- Flusso base lineare invariato: `Analizza → gestisci gli eventi → Applica
  incluse`, con i trattamenti dal menu che esce dopo Applica incluse.

## Repository e distribuzione

- **Unificazione branch**: `main` (default su GitHub) era fermo allo stato
  RC3; il branch di sviluppo `codex/breath-mouth-rc3` (nome storico) è stato
  unito in `main`. Il repository pubblico ora mostra lo stato reale 1.0.8.
- `index.xml` ReaPack rigenerato dal commit della release.

## Verifica

- Test CTest (Release) superati.
- Test di input GUI nativo REAPER (mouse/tastiera reali) superato.
- Test Lua superato.
- Audio originali e dataset di training intatti.