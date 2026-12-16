# NL Breath Click Studio 1.0.2 — interventi diretti e anteprima

Aggiornamento della versione stabile 1.0.1. Le funzioni di rilevazione,
revisione e riparazione restano quelle collaudate dalla suite di test
(42/42 CTest Release PASS).

## Novita' di questa versione

- **Interventi diretti sugli eventi selezionati**: i pulsanti "Attenua
  selezione", "Silenzia selezione", "Taglia selezione" e "Dimezza durata"
  funzionano anche senza aver tracciato un intervallo a mano: se e'
  selezionato un evento, l'intervento agisce sul suo intervallo. Prima era
  richiesto un intervallo temporale e i pulsanti sembravano non fare nulla.
- **Anteprima e Applica sulla barra dei comandi**: i pulsanti "Anteprima" e
  "Applica..." sono ora visibili nella barra principale (prima esistevano
  solo nel menu). Dopo aver cambiato modalita' (Attenua/Taglia/Dimezza) il
  messaggio di stato indica come ascoltare il risultato ed esportarlo.
- **Script Lua incluso nel pacchetto standalone**: la cartella `reaper/`
  con BreathClickStudio.lua e i moduli di supporto viaggia nel ZIP
  standalone, cosi' si puo' caricare il pannello REAPER manualmente senza
  aprire il repository.

## Come usarla

Come la 1.0.1: apri una registrazione completa, premi **Analizza**, rivedi
le regioni proposte. Per intervenire su un evento: selezionalo e premi un
pulsante di intervento (Attenua/Taglia/Dimezza/Silenzia), poi **Anteprima**
per ascoltarlo e **Applica...** per esportare il risultato. In REAPER usa
l'action **NL_Breath_Click_Studio** nel pannello.

## Limiti attuali

Il rilevamento non e' esaustivo e richiede revisione. L'ascolto
professionale resta decisivo. Sono ancora necessari il collaudo su Windows
pulito e le verifiche ad alto DPI. macOS e Linux non sono applicazioni GUI
distribuite. Non inviare audio privato su GitHub.