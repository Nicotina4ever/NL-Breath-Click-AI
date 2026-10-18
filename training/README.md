# training/ — copia versionata degli strumenti di addestramento

Questi file sono una COPIA di riferimento di:

    K:\AI\Auto_Editing\AI_Fiati\strumenti\

La versione di lavoro resta la' (gli script usano percorsi assoluti per il
dataset e i modelli in AI_Fiati/_lavoro). Questa copia esiste perche' la
pipeline non viva fuori da git: se il disco o la cartella spariscono, qui
c'e' almeno il codice.

Contenuto:
  verita.py                    verita' a terra in un posto solo
  valuta.py                    misura onesta (miss + falsi positivi)
  addestra_estrai_dataset.py   chiama bc_cli candidati e aggiunge le etichette
  addestra_rete.py             addestra 14 -> 16 -> 1, valida leave-one-file-out
  prova_iperparametri.py       griglia onesta degli iperparametri
  installa_modello.py          crea models/<nome>/rete.json + manifest: il
                               modello si sceglie dal menu Modello, senza
                               ricompilare

Dati e modelli NON sono qui: stanno in
    AI_Fiati/_lavoro/modello/   (dataset.json, pesi_rete.json, candidati/)
    AI_Fiati/modello/           (roba vecchia, non piu' usata)

Se modifichi la versione di lavoro, ricopia qui i file (o aggiorna questo
README se il percorso cambia).
