# NL Breath Click Studio 1.0.4 — tagli sovrapposti non piu' bloccanti

Aggiornamento della versione stabile 1.0.3. Le funzioni di rilevazione,
revisione e riparazione restano quelle collaudate dalla suite di test
(43/43 CTest Release PASS, incluso il test con mouse fisico).

## Novita' di questa versione

- **Interventi di timeline sovrapposti uniti, non rifiutati**: prima, due
  tagli (respiro + respiro, o un respiro e un click) che si sovrappongono
  nei confini originali facevano fallire l'intera anteprima con il messaggio
  "due interventi di timeline si sovrappongono". Ora gli intervalli che si
  intersecano vengono uniti e rimossi una sola volta, come nell'editing
  distruttivo di Audacity: il motore non blocca piu' l'anteprima perche' due
  eventi si toccano o si sovrappongono. La contabilita' dei campioni rimossi
  resta esatta (unione degli intervalli, nessuna doppia rimozione).

## Come usarla

Come la 1.0.3: apri una registrazione completa, premi **Analizza**, rivedi
le regioni proposte. Per intervenire su un evento: selezionalo (o lascia
fare la selezione automatica) e premi un pulsante di intervento
(Attenua/Taglia/Dimezza/Silenzia), poi **Anteprima** per ascoltarlo
(Ctrl+2 "Ascolta ELABORATO") e **Applica...** per esportare il risultato.
In REAPER usa l'action **NL_Breath_Click_Studio** nel pannello.

## Limiti attuali

Il rilevamento non e' esaustivo e richiede revisione. L'ascolto
professionale resta decisivo. Sono ancora necessari il collaudo su Windows
pulito e le verifiche ad alto DPI. macOS e Linux non sono applicazioni GUI
distribuite. Non inviare audio privato su GitHub.