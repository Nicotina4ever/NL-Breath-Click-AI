# NL Breath Click Studio 1.0.5 — UX dinamica, automazione e clipping

Questa release riorganizza l'interfaccia attorno a un flusso guidato e introduce
l'automazione delle etichette di training, oltre a esporre il rilevamento
clipping (ispirato a RX 12 De-clip) in entrambe le versioni.

## Pannello REAPER

- Flusso base in un'unica riga: **Analizza → Applica incluse → Ascolta**.
- **Applica incluse** apre un menu contestuale con il trattamento da applicare
  (Attenua / Silenzia / Taglia / Dimezza con % / Compatta voce / Mantieni sync),
  senza comandi sparsi da ricordare.
- **Automazione**: rimuovere un evento lo marca automaticamente come falso
  positivo; aggiungerne uno a mano lo marca come respiro mancato.
- **Profilo personale**: una volta creato si ricarica da solo alle analisi
  successive; il menu compare solo se non esiste ancora un profilo.
- **Informazioni** in alto a destra con il pulsante "?"; **Installa motore**
  dentro il menu Impostazioni. Niente voci ridondanti.
- Nuovo interruttore **Rileva clipping** (regioni al full scale).

## Standalone

- Stessa automazione: escludere un evento lo marca falso positivo, aggiungere
  una regione manuale la marca respiro mancato.
- Nuovo interruttore **Rileva clipping** nella barra degli strumenti.
- Il profilo personale attivo viene ricaricato automaticamente all'avvio.

## Verifica

- 43/43 test CTest (Release) superati.
- Test di input GUI nativo REAPER (mouse/tastiera reali) superato.
- Audio originali e dataset di training intatti.