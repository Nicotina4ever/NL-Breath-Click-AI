# ============================================================================
#  install.ps1 - Installazione di BreathClick AI Reducer 3.1.0
#
#  Uso:
#     .\install.ps1                  installa tutto
#     .\install.ps1 -SoloEditor       solo l'editor e la CLI
#     .\install.ps1 -ConScriptLua     aggiunge gli script per REAPER
#     .\install.ps1 -Disinstalla      rimuove tutto
#     .\install.ps1 -Prova            mostra cosa farebbe, senza toccare nulla
#
#  COSA INSTALLA, E DOVE
#  ---------------------
#  Tutto nella cartella dell'utente: NON serve l'amministratore e non si
#  scrive nel registro di sistema.
#
#     %LOCALAPPDATA%\BreathClick\                il programma
#     %APPDATA%\REAPER\Scripts\BreathClick\      gli script, solo se richiesti
#
#  COSA NON INSTALLA, E PERCHE'
#  ---------------------------
#  Niente plugin VST3: non serve al flusso di lavoro ed e' stato tolto.
#
#  Niente estensione C++ in UserPlugins: veniva caricata da REAPER a OGNI
#  avvio anche quando non la si usava. Al suo posto ci sono gli script Lua,
#  che REAPER legge solo quando lanci l'azione.
#
#  A REAPER appena aperto, BreathClick pesa ZERO.
#
#  Se una versione precedente aveva lasciato l'estensione in UserPlugins,
#  questo script prova a toglierla: sono 184 KB piu' i 13 MB di
#  onnxruntime.dll che non servono piu' a niente.
# ============================================================================

[CmdletBinding()]
param(
    [switch]$SoloEditor,
    [switch]$ConScriptLua,
    [switch]$Disinstalla,
    [switch]$Prova,
    [string]$InstallDir = "",
    [string]$ReaperScriptsDir = ""
)

$ErrorActionPreference = 'Stop'

$radice     = Split-Path -Parent $PSScriptRoot
$binari     = Join-Path $radice 'build\bin\Release'
$scriptLua  = Join-Path $radice 'reaper_lua'
$profili    = Join-Path $radice 'build\bin\Release\models'
$documenti  = Join-Path $radice 'docs'
$userPlugins = Join-Path $env:APPDATA 'REAPER\UserPlugins'

if (-not $InstallDir)       { $InstallDir = Join-Path $env:LOCALAPPDATA 'BreathClick' }
if (-not $ReaperScriptsDir) { $ReaperScriptsDir = Join-Path $env:APPDATA 'REAPER\Scripts\BreathClick' }

$script:azioni = 0
$script:errori = 0

# ---------------------------------------------------------------------------
#  Aiutanti
# ---------------------------------------------------------------------------
function Passo($testo) {
    Write-Host ""
    Write-Host "  $testo" -ForegroundColor Cyan
}

function Fatto($testo) {
    $script:azioni++
    if ($Prova) { Write-Host "    [prova] $testo" -ForegroundColor DarkGray }
    else        { Write-Host "    OK      $testo" -ForegroundColor Green }
}

function Manca($testo) {
    $script:errori++
    Write-Host "    MANCA   $testo" -ForegroundColor Yellow
}

function Copia($da, $a, $descrizione) {
    if (-not (Test-Path $da)) { Manca "$descrizione -- non trovato: $da"; return }
    if (-not $Prova) {
        $cartella = Split-Path -Parent $a
        if ($cartella -and -not (Test-Path $cartella)) {
            New-Item -ItemType Directory -Path $cartella -Force | Out-Null
        }
        Copy-Item $da $a -Recurse -Force
    }
    Fatto $descrizione
}

# ---------------------------------------------------------------------------
#  Disinstallazione
# ---------------------------------------------------------------------------
if ($Disinstalla) {
    Write-Host ""
    Write-Host "  Disinstallazione di BreathClick" -ForegroundColor Cyan

    foreach ($p in @($InstallDir, $ReaperScriptsDir)) {
        if (Test-Path $p) {
            if (-not $Prova) { Remove-Item $p -Recurse -Force }
            Fatto "rimossa $p"
        }
    }

    foreach ($nome in @('reaper_breathclick.dll', 'breathclick_loading.flag')) {
        $p = Join-Path $userPlugins $nome
        if (Test-Path $p) {
            if (-not $Prova) {
                try { Remove-Item $p -Force }
                catch { Manca "non riesco a togliere $nome (REAPER e' aperto?)"; continue }
            }
            Fatto "rimosso $nome da UserPlugins"
        }
    }

    Write-Host ""
    Write-Host "  Fatto. Gli script restano nella lista azioni di REAPER finche'"
    Write-Host "  non li togli a mano (Azioni -> Mostra elenco azioni -> Rimuovi)."
    Write-Host ""
    return
}

# ---------------------------------------------------------------------------
#  Controlli preliminari
# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "================================================================"
Write-Host "  BreathClick AI Reducer 3.1.0"
Write-Host "================================================================"
if ($Prova) {
    Write-Host "  MODALITA' PROVA: non viene modificato niente" -ForegroundColor Yellow
}

Passo "1. Controllo dei file da installare"

if (-not (Test-Path (Join-Path $binari 'bc_editor.exe'))) {
    Write-Host ""
    Write-Host "  Errore: gli eseguibili non sono stati compilati." -ForegroundColor Red
    Write-Host "  Esegui prima:  .\build.ps1" -ForegroundColor Red
    Write-Host ""
    exit 1
}
Fatto "trovati gli eseguibili in build\bin\Release"

# ---------------------------------------------------------------------------
#  Editor e CLI
# ---------------------------------------------------------------------------
Passo "2. Editor e riga di comando"

Copia (Join-Path $binari 'bc_editor.exe') (Join-Path $InstallDir 'bc_editor.exe') 'editor'
Copia (Join-Path $binari 'bc_cli.exe')    (Join-Path $InstallDir 'bc_cli.exe')    'riga di comando'

if (Test-Path $profili) {
    Copia $profili (Join-Path $InstallDir 'models') 'profili di rilevamento e modelli'
} else {
    Manca "cartella dei profili ($profili)"
}

if (Test-Path $documenti) {
    foreach ($doc in @('GUIDA_USO.md', 'INSTALLAZIONE.md', 'TROUBLESHOOTING.md', 'ARCHITETTURA.md')) {
        $p = Join-Path $documenti $doc
        if (Test-Path $p) { Copia $p (Join-Path $InstallDir $doc) "documentazione: $doc" }
    }
}

# ---------------------------------------------------------------------------
#  Script per REAPER (opzionali)
# ---------------------------------------------------------------------------
if (-not $SoloEditor) {
    $reaperPresente = Test-Path (Join-Path $env:APPDATA 'REAPER')

    if ($ConScriptLua -or $reaperPresente) {
        Passo "3. Script per REAPER"

        if (-not $reaperPresente) {
            Write-Host "    REAPER non risulta installato: salto gli script." -ForegroundColor Yellow
            Write-Host "    (si possono installare dopo con -ConScriptLua)"
        } else {
            # Gli script devono sapere dov'e' la CLI. Il percorso si scrive
            # dentro la configurazione, cosi' non va cercato a mano.
            $configDa = Join-Path $scriptLua 'BreathClick_config.lua'
            if (Test-Path $configDa) {
                $testo = [System.IO.File]::ReadAllText($configDa)

                $cli = Join-Path $InstallDir 'bc_cli.exe'
                $testo = $testo -replace 'C\.cli = \[\[.*?\]\]', "C.cli = [[$cli]]"

                $annotazioni = Join-Path $InstallDir 'annotazioni.txt'
                $testo = $testo -replace 'C\.annotazioni = \[\[.*?\]\]', "C.annotazioni = [[$annotazioni]]"

                if (-not $Prova) {
                    New-Item -ItemType Directory -Path $ReaperScriptsDir -Force | Out-Null
                    [System.IO.File]::WriteAllText(
                        (Join-Path $ReaperScriptsDir 'BreathClick_config.lua'), $testo,
                        (New-Object System.Text.UTF8Encoding($false)))
                }
                Fatto "configurazione con i percorsi giusti"
            }

            foreach ($f in (Get-ChildItem $scriptLua -Filter '*.lua')) {
                if ($f.Name -eq 'BreathClick_config.lua') { continue }
                Copia $f.FullName (Join-Path $ReaperScriptsDir $f.Name) "script: $($f.Name)"
            }

            $leggimi = Join-Path $scriptLua 'LEGGIMI.txt'
            if (Test-Path $leggimi) {
                Copia $leggimi (Join-Path $ReaperScriptsDir 'LEGGIMI.txt') 'istruzioni degli script'
            }

            Write-Host ""
            Write-Host "    In REAPER:  Azioni -> Mostra elenco azioni" -ForegroundColor Yellow
            Write-Host "                ReaScript: Carica..." -ForegroundColor Yellow
            Write-Host "                $ReaperScriptsDir\BreathClick_Main.lua" -ForegroundColor Yellow
            Write-Host "                e le azioni nuove:" -ForegroundColor Yellow
            Write-Host "                $ReaperScriptsDir\BreathClick_AnalizzaTraccia.lua" -ForegroundColor Yellow
            Write-Host "                $ReaperScriptsDir\BreathClick_Annota.lua" -ForegroundColor Yellow
            Write-Host "                $ReaperScriptsDir\BreathClick_Diagnostica.lua" -ForegroundColor Yellow
        }
    }
}

# ---------------------------------------------------------------------------
#  Pulizia della vecchia estensione
# ---------------------------------------------------------------------------
Passo "4. Pulizia di installazioni precedenti"

$trovati = @()
foreach ($nome in @('reaper_breathclick.dll', 'breathclick_loading.flag', 'onnxruntime.dll')) {
    if (Test-Path (Join-Path $userPlugins $nome)) { $trovati += $nome }
}

if ($trovati.Count -eq 0) {
    Fatto "nessun residuo da togliere"
} else {
    $reaperAperto = @(Get-Process -ErrorAction SilentlyContinue |
                      Where-Object { $_.ProcessName -match 'reaper' }).Count -gt 0

    if ($reaperAperto) {
        Write-Host ""
        Write-Host "    REAPER e' APERTO: non posso togliere i file vecchi." -ForegroundColor Yellow
        Write-Host "    Sono: $($trovati -join ', ')" -ForegroundColor Yellow
        Write-Host "    Chiudi REAPER e rilancia questo script." -ForegroundColor Yellow
        $script:errori++
    } else {
        foreach ($nome in $trovati) {
            if (-not $Prova) {
                try { Remove-Item (Join-Path $userPlugins $nome) -Force }
                catch { Manca "non riesco a togliere $nome"; continue }
            }
            Fatto "rimosso $nome (non serviva piu')"
        }
    }
}

# ---------------------------------------------------------------------------
#  Collegamento sul desktop
# ---------------------------------------------------------------------------
Passo "5. Collegamento sul desktop"

$desktop = [Environment]::GetFolderPath('Desktop')
$collegamento = Join-Path $desktop 'BreathClick.lnk'
$editorExe = Join-Path $InstallDir 'bc_editor.exe'

if (-not $Prova) {
    try {
        $shell = New-Object -ComObject WScript.Shell
        $lnk = $shell.CreateShortcut($collegamento)
        $lnk.TargetPath = $editorExe
        $lnk.WorkingDirectory = $InstallDir
        $lnk.Description = 'BreathClick AI Reducer'
        $lnk.Save()
        Fatto "collegamento sul desktop"
    } catch {
        Manca "collegamento desktop ($($_.Exception.Message))"
    }
} else {
    Fatto "collegamento sul desktop"
}

# ---------------------------------------------------------------------------
#  Riepilogo
# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "================================================================"
if ($script:errori -eq 0) {
    Write-Host "  Installazione completata" -ForegroundColor Green
} else {
    Write-Host "  Completata con $($script:errori) avvisi" -ForegroundColor Yellow
}
Write-Host "================================================================"
Write-Host ""
Write-Host "  Programma : $InstallDir"
Write-Host "  Editor    : $editorExe"
Write-Host "  CLI       : $(Join-Path $InstallDir 'bc_cli.exe')"
if ($ConScriptLua) { Write-Host "  REAPER    : $ReaperScriptsDir" }
Write-Host ""
Write-Host "  L'audio originale non viene MAI modificato: le correzioni si"
Write-Host "  applicano su una copia e ogni operazione e' annullabile."
Write-Host ""
Write-Host "  Per disinstallare:  .\install.ps1 -Disinstalla"
Write-Host ""
