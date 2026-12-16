# NL Breath Click Studio 1.0.3 — pulsanti sempre attivi e DPI per-monitor

Aggiornamento della versione stabile 1.0.2. Le funzioni di rilevazione,
revisione e riparazione restano quelle collaudate dalla suite di test
(43/43 CTest Release PASS, incluso il test con mouse fisico).

## Novita' di questa versione

- **I pulsanti di intervento agiscono sempre**: se non c'è nessuna selezione
  attiva ma il documento contiene regioni, i pulsanti "Taglia", "Dimezza",
  "Attenua", "Silenzia" e "Ripristina" selezionano automaticamente la prima
  regione e agiscono su di essa. Prima era richiesto un intervallo
  selezionato e i pulsanti sembravano non fare nulla.
- **DPI per-monitor (PerMonitorV2)**: l'applicazione dichiara ora la
  consapevolezza DPI per-monitor, cosi' l'interfaccia resta nitida e i
  pulsanti restano cliccabili anche su monitor ad alto DPI o misti
  (100%/150%/200%). Prima l'app era "system-aware" e su schermi ad alto DPI
  le coordinate dei controlli potevano non coincidere con il mouse.
- **Test con mouse fisico**: nuova prova automatizzata (bc_studio_real_mouse)
  che usa pywinauto/pyautogui per cliccare realmente i pulsanti con il mouse
  del sistema, verificando selezione regione, interventi e analisi.

## Come usarla

Come la 1.0.2: apri una registrazione completa, premi **Analizza**, rivedi
le regioni proposte. Per intervenire su un evento: selezionalo (o lascia
fare la selezione automatica) e premi un pulsante di intervento
(Attenua/Taglia/Dimezza/Silenzia), poi **Anteprima** per ascoltarlo e
**Applica...** per esportare il risultato. In REAPER usa l'action
**NL_Breath_Click_Studio** nel pannello.

## Limiti attuali

Il rilevamento non e' esaustivo e richiede revisione. L'ascolto
professionale resta decisivo. Sono ancora necessari il collaudo su Windows
pulito e le verifiche ad alto DPI. macOS e Linux non sono applicazioni GUI
distribuite. Non inviare audio privato su GitHub.