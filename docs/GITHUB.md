# Pubblicazione GitHub — registro locale

Repository https://github.com/Nicotina4ever/NL-Breath-Click-AI
Main pubblico (default): **main**, stato corrente 1.0.9.

Release corrente (stabile, latest): https://github.com/Nicotina4ever/NL-Breath-Click-AI/releases/tag/v1.0.9
Tag `v1.0.9` al commit `50051c7dcb2e13e33d8aa21fdc5b901dd4286b20`, quattro asset
(standalone ZIP, REAPER ZIP, `runtime-release.json`, `SHA256SUMS.txt`) con
digest GitHub/locali identici:

- standalone `5c03fe2cc649e64eb82c44d8e016a9ca926918f321b68ec2cb8192d20c21dc5d`
- REAPER `716430bc869e926c4eeeb2f9d3163326a0d99d126b6ea8942d568a095e038003`

`index.xml` ReaPack su `main` punta ai sorgenti del commit immutabile del tag
e al manifest release (`runtime-release.json` 1.0.9).

Pubblicazione/tag/release autorizzati espressamente. Push fast-forward,
nessuna storia privata pubblicata, nessuna riscrittura di `main` o dei branch
locali. Identità Nicotina4ever tramite Credential Manager in memoria: nessun
segreto in file o log, nessuna configurazione globale cambiata.

Verifiche di pubblicazione: build Release, CTest 43/43, dipendenze verificate
(110 file pinned), `verify_distributions` passed, collaudo GUI standalone con
screenshot. Test Lua/bridge/startup REAPER, installazione ZIP idempotente,
harness GUI nativo REAPER (16/16), installazione ReaPack end-to-end e workflow
sul progetto utente (17/17) superati sulla portable di test (21/12/2026).
Dettagli in [STATO_PROGETTO.md](../STATO_PROGETTO.md).

Le release precedenti (v1.0.0-rc.2 … v1.0.8) restano sul repository come
cronologia; la corrente è `v1.0.9`.