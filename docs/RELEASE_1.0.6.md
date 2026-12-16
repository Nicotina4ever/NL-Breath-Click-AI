# NL Breath Click Studio 1.0.6 — flusso base più pulito

Rilascio di rifinitura UX: il pannello REAPER in modalità base (quella che
vede l'utente) non ripete più i comandi di trattamento.

## Pannello REAPER

- **Modalità base lineare**: `Analizza → gestisci gli eventi → Applica incluse`.
  I trattamenti (Attenua / Silenzia / Taglia / Dimezza / Compatta voce / Mantieni
  sync) si scelgono dal menu che esce dopo **Applica incluse**, non da pulsanti
  sparpagliati da ricordare.
- La riga base contiene solo:Analizza, Applica incluse, Annulla lavoro, Aggiungi
  fiato, Aggiungi click, Impostazioni; poi Originale, Elaborato, Ascolta, Includi,
  Escludi, Approva tutti.
- **Modalità avanzata** ("Altri comandi"): set completo dei pulsanti per utenti
  esperti (trattamenti diretti, etichette, profili), con selezione traccia per
  "Analizza tracce".
- Automazione invariata: rimuovere un evento lo marca falso positivo, aggiungerne
  uno a mano lo marca respiro mancato.

## Standalone

Invariato rispetto alla 1.0.5 (flusso importa → analizza → seleziona → applica,
automazione etichette, profilo auto-ricaricato, rilevamento clipping).

## Verifica

- 43/43 test CTest (Release) superati (i due test GUI timing-sensitive sono
  flaky preesistenti e passano al rerun).
- Test di input GUI nativo REAPER (mouse/tastiera reali) superato: 16/16 check.
- Test Lua superato.
- Audio originali e dataset di training intatti.