# Pubblicare su GitHub

Questa guida spiega cosa va nel repository, cosa **non** ci va e perché, e come
pubblicare. Il punto delicato è uno solo — la licenza dell'SDK VST3 — ed è
meglio deciderlo prima di caricare che dopo.

---

## Prima di tutto: la decisione sulla licenza

Il progetto usa **due SDK di terze parti**, con situazioni diverse.

| SDK | Licenza | Si può ridistribuire? |
|---|---|---|
| **SDK REAPER** (Cockos) | stile zlib | Sì, con le sue condizioni |
| **kissfft** | BSD-3-Clause | Sì, con attribuzione |
| **SDK VST3** (Steinberg) | **doppia: proprietaria o GPLv3** | **Dipende — vedi sotto** |

### Il nodo

La `LICENSE.txt` dell'SDK VST3 dice, testualmente:

> This Software Development Kit is licensed under the terms of the Steinberg
> VST3 License, or alternatively under the terms of the General Public License
> (GPL) Version 3.
>
> **a) Proprietary Steinberg VST3 License**
> The Software Development Kit **may not be distributed in parts or its entirety
> without prior written agreement** by Steinberg Media Technologies GmbH.

Quindi, se pubblichi il plugin, hai due strade e nessuna terza:

**Strada A — GPLv3.** È la via libera e gratuita. Il plugin (e secondo la
dottrina corrente anche il resto del progetto che lo accompagna) diventa GPLv3:
chiunque può usarlo, studiarlo e ridistribuirlo, ma ogni opera derivata deve
restare GPLv3. Gli altri tre SDK sono compatibili.

**Strada B — licenza proprietaria Steinberg.** Serve un accordo firmato con
Steinberg. È la via per un plugin commerciale a sorgente chiuso, ma è una
pratica commerciale, non una casella da spuntare.

**Strada C — non pubblicare il plugin.** Pubblichi tutto il resto (editor, CLI,
estensione REAPER) sotto la licenza che preferisci, e tieni `vst3/` fuori dal
repository pubblico. Nessuno dei tre SDK rimanenti pone problemi.

> **Il repository NON contiene l'SDK VST3.** Questo è già risolto: l'SDK si
> clona dal repository ufficiale di Steinberg, che lo distribuisce lui stesso.
> Così non stai ridistribuendo nulla di Steinberg — ma la licenza del *tuo*
> plugin resta comunque soggetta alla scelta qui sopra.

### Cosa fare in pratica

Se scegli la **GPLv3**, aggiungi il file `LICENSE` con il testo della licenza.
GitHub lo propone direttamente: *Add file → Create new file → `LICENSE`* e poi
il pulsante **Choose a license template**. In alternativa:

```powershell
Invoke-WebRequest -Uri 'https://www.gnu.org/licenses/gpl-3.0.txt' -OutFile LICENSE
```

E aggiungi in cima al `README.md` una riga esplicita:

```markdown
## Licenza

GPL-3.0. Il plugin usa l'SDK VST3 di Steinberg, distribuito sotto doppia
licenza (proprietaria o GPLv3); questo progetto adotta la GPLv3.
```

---

## Cosa entra nel repository

Il repository preparato pesa **3,1 MB in 114 file**. Niente di tutto questo è
un caso.

| Contenuto | Nel repo | Perché |
|---|---|---|
| `core/`, `cli/`, `editor/`, `vst3/`, `reaper_ext/`, `tools/`, `tests/`, `shared/` | **sì** | Il progetto |
| `docs/`, `installer/`, `scripts/`, `README.md`, `build.ps1` | **sì** | Documentazione e strumenti |
| `third_party/kissfft` | **sì** | BSD-3, pochi file di sorgente compilati direttamente |
| `VST_SDK/` (209 MB) | **no** | Licenza Steinberg: si clona dalle fonti ufficiali |
| `third_party/reaper_sdk/` (18 MB) | **no** | Ridistribuibile, ma si scarica |
| `build/`, `build_reaper/` (1,4 GB) | **no** | Prodotti di compilazione |
| `cmake-3.28.6-windows-x86_64/` (111 MB) | **no** | È uno strumento, non codice |
| `build/package/*.zip` (0,4 MB) | **no** | Va nelle *Release*, non nel repository |

Senza queste esclusioni il primo `git push` **fallirebbe**: GitHub rifiuta i file
oltre 100 MB. Con la rimozione di ONNX Runtime il problema si è molto ridotto:
le dipendenze ricostruibili sono passate da 70 MB di runtime a nessuna.

---

## Come pubblicare

Il repository git è già inizializzato con le esclusioni corrette.

```powershell
cd AI_BreathClick

# 1. Controlla cosa sta per essere versionato (deve essere ~114 file, ~3 MB)
git add -A --dry-run | Measure-Object

# 2. Aggiungi tutto e verifica la dimensione
git add -A
git status --short

# 3. Primo commit
git commit -m "BreathClick AI Reducer 3.0.0: editor, CLI, plugin VST3 ed estensione REAPER"

# 4. Rinomina il ramo principale
git branch -M main

# 5. Collega il repository remoto (crealo vuoto su GitHub, SENZA README)
git remote add origin https://github.com/TUO-UTENTE/breathclick.git
git push -u origin main
```

**Non aggiungere README, .gitignore o LICENSE durante la creazione su GitHub**:
il repository locale li ha già e si creerebbe un conflitto al primo push. Crea
il repository **vuoto**.

### Se il push viene rifiutato per dimensione

Significa che qualcosa è sfuggito alle esclusioni. Per trovarlo:

```powershell
git add -A --dry-run |
  ForEach-Object { if ($_ -match "add '(.+)'") { $Matches[1] } } |
  ForEach-Object { Get-Item $_ -ErrorAction SilentlyContinue } |
  Where-Object { $_.Length -gt 1MB } |
  Sort-Object Length -Descending |
  Select-Object -First 10 Name, @{n='MB';e={[math]::Round($_.Length/1MB,1)}}
```

---

## Cosa deve fare chi clona

Il repository da solo **non compila**: mancano gli SDK. È voluto. Chi clona deve
eseguire:

```powershell
.\scripts\fetch_dependencies.ps1
```

Clona SDK REAPER e SDK VST3 dalle fonti ufficiali. **Non scarica più nessun
runtime di inferenza**: ONNX Runtime è stato rimosso dal progetto. Poi:

```powershell
.\build.ps1 -Test
```

Gli SDK vengono clonati da revisioni fissate, non da "l'ultima disponibile":
aggiornarli è una scelta deliberata, non un effetto collaterale di un download.

Se uno degli SDK è già sul computer, si può evitare il download indicando il
percorso con le variabili d'ambiente `REAPER_SDK_DIR` e
`VST3_SDK_ROOT` — il `CMakeLists.txt` le rispetta già.

---

## Pubblicare il pacchetto

Il file `BreathClick-3.0.0-win64.zip` da 27 MB **non va nel repository**:
andrebbe versionato a ogni modifica e gonfierebbe la storia di git in modo
irreversibile (i file rimossi restano nella storia per sempre).

Va nelle **Release**:

```powershell
.\build.ps1 -Test -Package
```

Poi su GitHub: *Releases → Draft a new release*, tag `v3.0.0`, e allega il file
`build\package\BreathClick-3.0.0-win64.zip`. Il campo di descrizione può
contenere il contenuto di `LEGGIMI.txt`.

Il vantaggio concreto: il link di download resta stabile e separato dal codice,
e chi scarica trova già lo SHA-256 accanto nello ZIP.

---

## Aggiungere un'icona al README

Se vuoi un'immagine di anteprima, mettila in `docs/` e richiamala. Ricorda che
le immagini finiscono nel repository (e quindi nella storia): meglio poche e
piccole.

---

## Riepilogo delle decisioni

| Domanda | Risposta |
|---|---|
| L'SDK VST3 va nel repo? | **No**, per licenza. Si clona con lo script |
| Il pacchetto ZIP va nel repo? | **No**, va nelle Release |
| Licenza del progetto? | GPLv3 se pubblichi il plugin, altrimenti a tua scelta |
| Serve LFS? | **No**, con queste esclusioni il repository è di pochi MB |
