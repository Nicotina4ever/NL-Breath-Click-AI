# NL Breath Click Studio 1.0.7 — rifinitura UX e anteprima waveform

Rilascio stabile di rifinitura: la standalone allinea la sua barra degli
strumenti al pannello REAPER e mostra il risultato modificato sulla timeline.

## Standalone

- **Pulsante "?" in alto a destra**: apre le informazioni sul programma, come
  nel pannello REAPER. Le informazioni non sono più nascoste solo nel menu.
- **Anteprima e Applica ed esporta**: dopo l'elaborazione si vede il risultato
  modificato direttamente sulla timeline dell'onda, con un tasto per applicare
  le modifiche al file.
- Flusso invariato: importa → analizza → seleziona → applica, automazione delle
  etichette (rimuovere un evento lo marca falso positivo, aggiungerne uno a mano
  lo marca respiro mancato), profilo auto-ricaricato, rilevamento clipping e
  plosive.

## Pannello REAPER

- **Flusso base lineare**: `Analizza → gestisci gli eventi → Applica incluse`.
  I trattamenti (Attenua / Silenzia / Taglia / Dimezza / Compatta voce / Mantieni
  sync) si scelgono dal menu che esce dopo **Applica incluse**.
- **Modalità avanzata** ("Altri comandi") a categorie dinamiche: Gestione eventi,
  Trattamenti, Click e schiocchi, Profilo e training, Visualizza e audio, Motore
  e impostazioni.
- Pulsante "?" in alto a destra per le informazioni.

## Analisi dei plugin di riferimento (REA)

Analisi statica dei cinque VST3 di riferimento (Nectar 4 Breath Control, RX 12
Breath/De-click/De-clip/Mouth De-click): sono shell PluginHook senza DSP
recuperabile — la risorsa PE `IZCORE/PATH` punta a `iZRX12Core.dll` /
`iZNectar4Core.dll`, caricate a runtime e non presenti nei file né nelle
cartelle di installazione. Le funzionalità utili sono state implementate nella
nostra app in maniera nativa (rilevamento plosive, click, clipping), non
estratte dai plugin.

## Verifica

- Test CTest (Release) superati.
- Test di input GUI nativo REAPER (mouse/tastiera reali) superato.
- Test Lua superato.
- Audio originali e dataset di training intatti.