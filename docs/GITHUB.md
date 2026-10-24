# Pubblicazione preparata, push non autorizzato

Remoto: https://github.com/Nicotina4ever/NL-Breath-Click-AI.git
Il main letto il 24 ottobre 2026 e' 6e65433: un solo README iniziale.
Il ramo locale public/main e' **5b47a75ce04c9258ace21b994dea198a798e34a9**, creato sopra quel commit con il solo albero
corrente verificato, senza gli antenati privati dei branch di sviluppo.
Non si riscrive la cronologia locale e non si usa force.

Esclusi: audio anche sintetico, dataset, pesi legacy/personali, ONNX, DLL,
cache, build, pacchetti, output e documenti interni di avanzamento.
Inclusi: standalone e REAPER correnti, test necessari, sorgenti delle
dipendenze fissati, guide, licenze e proposta MIT per il codice BreathClick.
La licenza e' parte del contenuto da approvare prima della pubblicazione.

Verifiche richieste: elenco e dimensioni di ogni oggetto raggiungibile dal
ramo pubblico; ricerca segreti e riferimenti privati; nessun antenato locale
privato; build/test da checkout pulito con artefatti esterni condivisi.
Report tecnici locali sotto build/workspace_cleanup, non nel ramo pubblico.

Comando destinato all'approvazione, da ricontrollare sul remoto prima di usarlo:
`git -c push.followTags=false push origin refs/heads/public/main:refs/heads/main`
Nessun altro branch, tag, ZIP o runtime viene pubblicato con quel comando.

## Verifica conclusa

287 file, circa 3,94 MiB di blob raggiungibili; due commit. Scan di tutti gli
oggetti PASS, pesi privati esclusi anche per identificativo blob. Checkout
pulito Release e 33/33 CTest PASS; package finale GUI/audio PASS. Ramo pubblico
e binari condividono il medesimo sorgente C++; gli ultimi ritocchi riguardano
documentazione e packaging, verificato eseguendo lo script effettivo.

Tutti i branch di sviluppo rimangono locali. Nessun push gia' eseguito.
L'autorizzazione richiesta comprende la proposta MIT in LICENSE e il solo
aggiornamento fast-forward di main, senza tag, release binarie o force.
