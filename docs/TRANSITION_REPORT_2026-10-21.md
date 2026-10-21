# Raccordi Taglia/Dimezza — misura baseline

Misura sui file revisionati 1919:

| file | giunzione | salto massimo adiacente | RMS locale |
|---|---:|---:|---:|
| Taglia | 6,9897 s | 0,01115 | 0,00451 |
| Taglia | 14,9193 s | 0,00363 | 0,00189 |
| Dimezza 50% | 7,0162 s | 0,01775 | 0,00548 |
| Dimezza 50% | 15,0088 s | 0,01647 | 0,00573 |

Il raccordo attuale e' una rampa fade-out/fade-in, non un overlap-add. I salti
adiacenti misurati sono piccoli, ma questo non certifica l'assenza di artefatti
percettivi. La baseline e' mantenuta; un overlap-add con contabilita' esatta
dei campioni e aggiornamento TimeMap resta un'evoluzione da valutare in ascolto.
