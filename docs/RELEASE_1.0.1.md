# NL Breath Click Studio 1.0.1 — clipping rilevato (RX 12 De-clip)

Aggiornamento della versione stabile 1.0.0. Le funzioni di rilevazione,
revisione e riparazione restano quelle collaudate dalla suite di test
(42/42 CTest Release PASS).

## Novita' di questa versione

- **Rilevamento del clipping** (ispirato a RX 12 De-clip): il motore segnala
  le regioni al full scale — distorsione irreversibile da piena scala — come
  eventi distinti con classificazione "clipping". Le regioni di clipping sono
  evidenziate in arancio nella forma d'onda, con titolo "Clipping - regione al
  full scale", e sono marcate **da rivedere** (non vengono auto-riparate perche'
  la distorsione non e' recuperabile con la riparazione dei click).
- Rilevamento opt-in: nella CLI `bc_studio_cli analyze --clips 1` e
  `bc_cli --detect-clips`. Nella GUI l'attivazione segue le impostazioni del
  rilevatore.
- Corretto un bug che scartava le regioni di clipping durante la fusione degli
  eventi (limite di durata dei click).

## Come usarla

Come la 1.0.0: apri una registrazione completa, scegli le rilevazioni e premi
**Analizza**. Rivedi le regioni proposte, correggi i bordi trascinando, e
confronta Originale / Elaborato / Solo rimosso prima di esportare. In REAPER
usa l'action **NL_Breath_Click_Studio** nel pannello.

## Limiti attuali

Il rilevamento non e' esaustivo e richiede revisione. Il clipping rilevato e'
una segnalazione: la distorsione da piena scala non viene "riparata"
automaticamente. L'ascolto professionale resta decisivo. Sono ancora necessari
il collaudo su Windows pulito e le verifiche ad alto DPI. macOS e Linux non sono
applicazioni GUI distribuite. Non inviare audio privato su GitHub.