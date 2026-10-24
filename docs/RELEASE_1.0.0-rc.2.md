# BreathClick Studio 1.0.0-rc.2

Candidate Windows x64 successiva alla RC1. Non e' la 1.0 definitiva:
restano l'ascolto professionale dell'utente e il collaudo su Windows pulito.

- Due strumenti espliciti: REGIONI e SELEZIONE TEMPO. Fascia visibile durante
  e dopo il drag, confini correggibili, tempi/durata, capture e autoscroll.
- Interventi manuali Attenua, Silenzia, Taglia, Dimezza durata e Ripristina,
  anche senza rilevamenti. Piano non distruttivo, un Undo per operazione,
  salvataggio/riapertura e stessa elaborazione per anteprima ed export.
  Taglia/Dimezza manuali usano raccordi senza accorciamenti aggiuntivi da
  overlap del crossfade; il 50% e' arrotondato al campione.
- Selezione multipla e per intervallo, filtri respiri/click/manuali/automatici/
  esclusi/incerti e click in blocco. I filtri cambiano la vista; Includi/Escludi
  cambiano il piano. Nessuna approvazione individuale obbligatoria.
- Rosso indica click, giallo respiro, ciano intervento manuale, grigio escluso.
  Contatori distinti, esito del motore e riepilogo delle label di apprendimento.
- Originale ed Elaborato mantengono buffer distinti; il timer dell'editor
  precedente non puo' sostituirli. Una modifica invalida l'anteprima.
- Sovrapposizioni di gain: prevale la riduzione maggiore, senza sommarle.
  Click sovrapposti riparati una volta; interventi di timeline incompatibili
  vengono segnalati e non applicati parzialmente.
- Provenienza e score AI conservati attraverso detector, documento, sessione
  e piano. Metodo effettivo/frame di inferenza registrati; sessioni legacy
  senza tale prova indicate come non documentate. Un modello esplicito
  inesistente genera errore senza sostituzioni silenziose.
- Includi/Escludi non cancellano le label umane verificate. I negativi restano
  in sessione anche se esclusi dal piano di applicazione. Label opposte con
  intervalli sovrapposti impediscono la creazione del calibratore. L'export
  non altera provenienza o cronologia delle decisioni.

Collaudi ricostruiti sulle copie: **A 62 = 34 incluse + 28 escluse**, **B 27 =
14 incluse + 13 escluse**. I 13 falsi positivi di B sono salvati in sessione;
i tre confirmed del piano sono respiri mancati positivi. Gli intervalli
inclusi coincidono con quelli dei piani originari. Durata invariata in Attenua
e delta campioni esterni agli interventi pari a zero su entrambi. Fusion
eseguita: 12.706/4.642 frame con impostazioni CLI di prova. I conteggi non
misurano accuratezza e non vanno confrontati con la GUI revisionata che
comprende click e modifiche manuali.

Test riproducibili nel repository: bc_rc2_tests, bc_studio_rc2_gui e
standalone/tests/audit_professional_rc2.py (solo copie locali non distribuite).
La release registra 31 CTest; esiti finali, provenienza e hash in
STATO_PROGETTO.md e docs/RELEASE_VALIDATION.md del repository. Nessuna
registrazione privata nel pacchetto. Seguire COLLAUDO_RC.md per il solo
ascolto/uso reale: non occorre ripetere i controlli tecnici automatizzati.

Nessun fine-tuning, nessun peso ONNX modificato o miglioramento percettivo
dichiarato. Restano Windows pulito, DPI/temi diversi dal banco a 96 DPI e
profilo con label sufficienti su registrazioni indipendenti. Limiti audio:
dispositivo Windows predefinito, FLAC solo input, bext TimeReference originale
dopo i tagli. La RC1 e' conservata separatamente.
