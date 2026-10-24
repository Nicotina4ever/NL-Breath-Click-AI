# Verifica della candidate — Studio 1.0.0-rc.2

2026-10-24. RC1 conservata; esiti storici in RELEASE_VALIDATION_RC1.md.
Versione finale 1.0 non dichiarata.

- Workspace Release: 31/31 CTest realmente eseguiti in 102,39 s, nessun salto.
  Log build/rc2-build.log e build/rc2-final-ctest.log.
- Copie professionali: build/rc2-professional.log, delta esterno 0.0,
  originali e JSON copiati invariati; 34/14 applicati e zero rifiutati.
- Dipendenze: 111 impronte SHA-256 conformi, nessun download o sostituzione.
- Configurazione BC_REQUIRE_RELEASE_TESTS=ON, Python esplicito e fixture
  sintetiche sostitutive; AppData/TEMP isolati sotto build/validation.

Prossimo: checkpoint locale dopo il verde, archivio sorgente separato,
build/test da zero, package e verifica completa ZIP estratto. Registrare qui
commit sorgente e SHA dello ZIP soltanto dopo le verifiche riuscite.
I gate esterni sono in COLLAUDO_RC2.md; non occorre ripetere test automatici.
