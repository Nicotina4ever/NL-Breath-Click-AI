# Release candidate 0.1.0-beta — verifica e consegna

Data: 21 ottobre 2026.

## Stato

Release candidata per collaudo manuale, non ancora una distribuzione
professionale certificata. Non è stata eseguita una prova su una macchina
Windows pulita.

## Verifica snapshot GitHub pulito b686266

- Commit: `b686266e1524a89b7fd694790c3706b911b23b69`
- File tracciati: **125**
- Dimensione: **1.469.995 byte**
- Nessun file audio originale, ONNX, peso, dataset o annotazione privata
  risulta tracciato.
- Nessuna API key, password, token, chiave privata o email personale trovata
  nella scansione dei file testuali.
- Sono presenti riferimenti a percorsi locali in documenti e script di
  sviluppo (83 occorrenze, in particolare report storici e AGENTS); non sono
  segreti, ma non sono stati inclusi nel pacchetto distributivo.
- Le licenze di terze parti erano solo riassunte in `THIRD_PARTY_NOTICES.md`:
  mancavano i testi completi. La release aggiunge `LICENSES/` con ONNX
  Runtime MIT, Respiro-en MIT, kissfft BSD-3-Clause e notice Microsoft VC++
  Runtime.

## Riproducibilità

Sono state eseguite due build da albero sorgente pulito:

1. snapshot `b686266`, con `third_party/` e `models/generale/` copiati
   localmente;
2. commit release `36ab7c3`, con le stesse dipendenze locali.

Entrambe hanno configurato e compilato con Visual Studio 2022 e CMake 3.28.6;
**16/16 test CTest** sono passati in entrambe. Anche lo snapshot pulito della
release (120 file) è stato compilato e testato con 16/16 test, includendo i
profili `models/base` e `models/esempio_trattato`; il profilo protetto
`models/addestrato` non è stato pubblicato.

I binari delle due build non sono bit-identici: percorsi di build, timestamp e
PDB rendono il risultato non deterministico. La riproducibilità verificata è
funzionale (stesso sorgente, stesse dipendenze, stessi test), non bit-per-bit.
**Non è stata provata una build su un Windows pulito senza Visual Studio.**
Le istruzioni per dipendenze e modello sono in `BUILDING.md`.

## Pacchetto

- `dist\BreathClickStudio_0.1.0-beta.zip`
- SHA-256: `ad1db7fe054acba613ad8e2b3a8b3a53bd1028531ca10b0a3bd3c826a7aac53b`
- Contiene solo ciò che serve all'uso: GUI, CLI, runtime ONNX/VC++, modello
  Respiro-en, README, guida, protocollo beta, attribuzioni e licenze.
- Non contiene report dimostrativi, `STATO_PROGETTO`, report di fusione,
  conformità WAV, raccordi, build, `third_party`, `AI_Fiati`, `python_win` o
  percorsi locali assoluti.
- Il test `bc_studio_cli.exe selftest` è stato eseguito sul pacchetto
  estratto: OK.

## Licenze

- ONNX Runtime — MIT (Microsoft).
- Respiro-en — MIT (Dong Yang, Tomoki Koriyama, Yuki Saito).
- kissfft — BSD-3-Clause (Mark Borgerding).
- Microsoft Visual C++ Runtime — notice e condizioni di redistribuzione,
  con rinvio ai termini Microsoft prevalenti.

## Beta test

`packaging/BETA_TEST_PROTOCOL.md` copre Attenua, Taglia, Dimezza, revisione
dei falsi positivi, sessioni, batch revisionato, errori, integrità degli
originali e ascolto dei raccordi. La checklist breve è in fondo al protocollo.

## GitHub

Lo snapshot b686266 è stato verificato e non è stato modificato. È pronto un
nuovo snapshot pulito della release:

- percorso: `_github_export/NL-Breath-Click-AI-0.1.0-beta`
- commit: indicato dal repository di snapshot
- file: 120
- branch locale: `studio-breathclick-0.1.0-beta`
- remote `origin` configurato, nessun push eseguito.

Il repository remoto è attualmente pubblico: serve autorizzazione esplicita
prima di pubblicare. Non va pubblicata la cronologia locale completa e non va
usato force push.
