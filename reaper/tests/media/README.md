# Media sintetici per i test P1

Questi WAV non contengono audio dell'utente. Sono toni sinusoidali a -20 dBFS
generati per il collaudo:

- `probe.wav` — 5 s, usato dalla sonda e come seconda traccia;
- `spot00.wav` … `spot09.wav` — 5 s, usati dal test REAPER e dal mock.

Sono necessari per verificare numericamente l'attenuazione (-12 dB) senza
toccare le registrazioni originali. Non vanno inclusi nel pacchetto rivolto
agli utenti finali.

Per rigenerarli: sono creati con il modulo `wave` di Python; la procedura è
descritta in `P1_STATO_E_CONSEGNA.md`. Se servono altre durate, rigenerare i
file e rieseguire `test_p1.py` e `P1_REAPER_TEST.lua`.
