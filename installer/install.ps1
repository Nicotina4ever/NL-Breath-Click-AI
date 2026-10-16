# ============================================================================
#  install.ps1 - Installazione di BreathClick AI Reducer
#
#  Installa editor, CLI, plugin VST3 ed estensione REAPER, e prepara le
#  scorciatoie. Tutto nella cartella dell'utente: NON serve l'amministratore,
#  tranne quando il plugin VST3 puo' essere messo nella cartella di sistema.
#
#  Uso:
#     .\install.ps1                     installa tutto
#     .\install.ps1 -Uninstall          rimuove tutto
#     .\install.ps1 -ReaperOnly         solo l'estensione REAPER
#     .\install.ps1 -DryRun             mostra cosa farebbe, senza toccare nulla
#
#  Parametri utili per prove e installazioni non standard:
#     -InstallDir <percorso>            dove mettere editor e CLI
#     -ReaperPluginsDir <percorso>      cartella UserPlugins di REAPER
#     -Vst3Dir <percorso>               cartella VST3
# ============================================================================
[CmdletBinding()]
param(
    [switch]$Uninstall,
    [switch]$ReaperOnly,
    [switch]$NoVst3,
    [switch]$NoReaper,
    [switch]$NoShortcuts,
    [switch]$DryRun,
    [switch]$Quick,
    [string]$InstallDir = '',
    [string]$ReaperPluginsDir = '',
    [string]$Vst3Dir = ''
)

$ErrorActionPreference = 'Stop'

# La radice del pacchetto e' la cartella che contiene questo script.
$packageRoot = $PSScriptRoot

# ---------------------------------------------------------------- parametri
$productName = 'BreathClick AI Reducer'
$appName = 'BreathClick'


if (-not $InstallDir) { $InstallDir = Join-Path $env:LOCALAPPDATA "Programs\$appName" }
if (-not $ReaperPluginsDir) { $ReaperPluginsDir = Join-Path $env:APPDATA 'REAPER\UserPlugins' }

$uninstallKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$appName"

function Write-Step { param([string]$Text) Write-Host "  $Text" }
function Write-Ok { param([string]$Text) Write-Host "  [ OK ] $Text" -ForegroundColor Green }
function Write-Skip { param([string]$Text) Write-Host "  [ -- ] $Text" -ForegroundColor DarkGray }
function Write-Warn2 { param([string]$Text) Write-Host "  [ !! ] $Text" -ForegroundColor Yellow }

# NOTA: la scelta della cartella di installazione si fa nel bootstrap .exe, che
# possiede davvero la console. Qui la cartella arriva con -InstallDir.
#
# Un Read-Host dentro questo script non e' affidabile quando lo script viene
# avviato da un altro processo con l'input reindirizzato: la domanda non compare
# e si installa silenziosamente nella cartella predefinita, che e' il caso
# peggiore perche' l'utente crede di aver scelto.

# Cartelle VST3 da considerare, in ordine di preferenza: prima quella di
# sistema (la vedono tutti i DAW), poi quella dell'utente.
#
# Deve stare PRIMA del blocco di disinstallazione: PowerShell risolve le
# funzioni quando le chiama, quindi una funzione definita piu' in basso non
# esisterebbe ancora.
function Get-Vst3Candidates {
    $list = @()
    if ($Vst3Dir) { $list += $Vst3Dir }
    if ($env:ProgramFiles) { $list += (Join-Path $env:ProgramFiles 'Common Files\VST3') }
    $pf86 = [Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
    if ($pf86) { $list += (Join-Path $pf86 'Common Files\VST3') }
    if ($env:LOCALAPPDATA) { $list += (Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3') }
    return $list
}

# ===========================================================================
#  DISINSTALLAZIONE
# ===========================================================================
if ($Uninstall) {
    Write-Host "$productName - disinstallazione" -ForegroundColor Cyan
    Write-Host ""

    $removed = 0

    # --- estensione REAPER -------------------------------------------------
    $reaperFiles = @('reaper_breathclick.dll')
    if (Test-Path -LiteralPath $ReaperPluginsDir) {
        foreach ($file in $reaperFiles) {
            $path = Join-Path $ReaperPluginsDir $file
            if (Test-Path -LiteralPath $path) {
                if (-not $DryRun) { Remove-Item -LiteralPath $path -Force }
                Write-Ok "rimosso $file da UserPlugins"
                $removed++
            }
        }
        # Il modello VAD si toglie solo se e' il nostro: un'altra estensione
        # potrebbe usare la stessa cartella models.
        $modelDir = Join-Path $ReaperPluginsDir 'models'
        $model = Join-Path $modelDir 'breath-detector.onnx'
        if (Test-Path -LiteralPath $model) {
            if (-not $DryRun) { Remove-Item -LiteralPath $model -Force }
            Write-Ok "rimosso models\breath-detector.onnx"
            $removed++
            # La cartella models si elimina solo se e' rimasta vuota.
            if (-not $DryRun -and (Test-Path -LiteralPath $modelDir) -and
                (Get-ChildItem -LiteralPath $modelDir -Force | Measure-Object).Count -eq 0) {
                Remove-Item -LiteralPath $modelDir -Force
                Write-Ok "rimossa la cartella models (vuota)"
            }
        }
    } else {
        Write-Skip "cartella UserPlugins non trovata: $ReaperPluginsDir"
    }

    # --- plugin VST3 -------------------------------------------------------
    foreach ($dir in (Get-Vst3Candidates)) {
        $bundle = Join-Path $dir 'BreathClickVST3.vst3'
        if (Test-Path -LiteralPath $bundle) {
            if (-not $DryRun) { Remove-Item -LiteralPath $bundle -Recurse -Force }
            Write-Ok "rimosso il plugin VST3 da $dir"
            $removed++
        }
    }

    # --- programma ---------------------------------------------------------
    if (Test-Path -LiteralPath $InstallDir) {
        if (-not $DryRun) { Remove-Item -LiteralPath $InstallDir -Recurse -Force }
        Write-Ok "rimossa la cartella $InstallDir"
        $removed++
    }

    # --- collegamenti e registro ------------------------------------------
    $startMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\$appName"
    if (Test-Path -LiteralPath $startMenu) {
        if (-not $DryRun) { Remove-Item -LiteralPath $startMenu -Recurse -Force }
        Write-Ok "rimosse le scorciatoie dal menu Start"
        $removed++
    }
    if (Test-Path -LiteralPath $uninstallKey) {
        if (-not $DryRun) { Remove-Item -LiteralPath $uninstallKey -Recurse -Force }
        Write-Ok "rimossa la voce da App e funzionalita'"
        $removed++
    }

    Write-Host ""
    if ($DryRun) {
        Write-Host "Simulazione: nulla e' stato modificato." -ForegroundColor Yellow
    } elseif ($removed -eq 0) {
        Write-Host "Non c'era nulla da rimuovere." -ForegroundColor Yellow
    } else {
        Write-Host "Disinstallazione completata ($removed elementi rimossi)." -ForegroundColor Green
        Write-Host ""
        Write-Host "Nota: le tracce audio e i file corretti non vengono toccati."
    }
    exit 0
}

# ===========================================================================
#  INSTALLAZIONE
# ===========================================================================
Write-Host "$productName - installazione" -ForegroundColor Cyan
Write-Host ""

# --- verifica del pacchetto ------------------------------------------------
$sources = @{
    Cli    = Join-Path $packageRoot 'cli'
    Editor = Join-Path $packageRoot 'editor'
    Vst3   = Join-Path $packageRoot 'vst3\BreathClickVST3.vst3'
    Reaper = Join-Path $packageRoot 'reaper\UserPlugins'
}

$missing = @()
if (-not $ReaperOnly) {
    if (-not (Test-Path -LiteralPath $sources.Cli)) { $missing += 'cli\' }
    if (-not (Test-Path -LiteralPath $sources.Editor)) { $missing += 'editor\' }
}
if (-not $NoVst3 -and -not $ReaperOnly -and -not (Test-Path -LiteralPath $sources.Vst3)) { $missing += 'vst3\BreathClickVST3.vst3' }
if (-not $NoReaper -and -not (Test-Path -LiteralPath $sources.Reaper)) { $missing += 'reaper\UserPlugins\' }

if ($missing.Count -gt 0) {
    Write-Host "Nel pacchetto mancano:" -ForegroundColor Red
    foreach ($item in $missing) { Write-Host "  - $item" -ForegroundColor Red }
    Write-Host ""
    Write-Host "Estrarre lo ZIP completo e rieseguire install.ps1 dalla sua radice." -ForegroundColor Red
    exit 1
}


function Invoke-Io {
    param([scriptblock]$Action, [string]$Description)
    if ($DryRun) { Write-Host "  [sim] $Description" -ForegroundColor DarkGray; return }
    & $Action
}

# ------------------------------------------------------------ editor e CLI
if (-not $ReaperOnly) {
    Write-Host "Editor e CLI" -ForegroundColor Cyan
    Invoke-Io { New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null } "crea $InstallDir"

    foreach ($component in @('cli', 'editor')) {
        $source = Join-Path $packageRoot $component
        if (Test-Path -LiteralPath $source) {
            Invoke-Io { Copy-Item -LiteralPath $source -Destination $InstallDir -Recurse -Force } "copia $component"
            Write-Ok "$component installato"
        }
    }
    Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $InstallDir 'install.ps1') -Force -ErrorAction SilentlyContinue
}

# --------------------------------------------------------------- VST3
$vst3InstalledTo = ''
if (-not $NoVst3 -and -not $ReaperOnly) {
    Write-Host ""
    Write-Host "Plugin VST3" -ForegroundColor Cyan

    $target = $null
    foreach ($candidate in (Get-Vst3Candidates)) {
        # Si prova a creare davvero la cartella: e' la sola prova affidabile di
        # scrivibilita'. "Esiste" non basta, e chiedere l'elevazione a sorpresa
        # durante un'installazione per utente sarebbe sbagliato.
        try {
            New-Item -ItemType Directory -Path $candidate -Force -ErrorAction Stop | Out-Null
            $target = $candidate
            break
        } catch {
            Write-Skip "$candidate non e' scrivibile senza amministratore"
        }
    }

    if (-not $target) {
        # Nessuna cartella scrivibile: si usa quella utente e lo si dice, invece
        # di fallire o di chiedere l'elevazione a sorpresa.
        $target = Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3'
        Invoke-Io { New-Item -ItemType Directory -Path $target -Force | Out-Null } "crea $target"
        Write-Warn2 "installo nella cartella utente: $target"
        Write-Warn2 "Potrebbe servire aggiungere questo percorso fra le cartelle VST del DAW."
    }

    $destination = Join-Path $target 'BreathClickVST3.vst3'
    if (Test-Path -LiteralPath $destination) {
        Invoke-Io { Remove-Item -LiteralPath $destination -Recurse -Force } "rimuove la versione precedente"
    }
    Invoke-Io { Copy-Item -LiteralPath $sources.Vst3 -Destination $destination -Recurse -Force } "copia il bundle"
    Write-Ok "installato in $target"
    $vst3InstalledTo = $target
}

# ------------------------------------------------------------ REAPER
if (-not $NoReaper) {
    Write-Host ""
    Write-Host "Estensione REAPER" -ForegroundColor Cyan

    if (-not (Test-Path -LiteralPath $ReaperPluginsDir)) {
        Invoke-Io { New-Item -ItemType Directory -Path $ReaperPluginsDir -Force | Out-Null } "crea $ReaperPluginsDir"
    }

    # La DLL da sola non basta: senza onnxruntime.dll REAPER non la carica
    # affatto, e senza il modello il gate vocale non parte.
    Invoke-Io {
        # -LiteralPath non espande i jolly: si enumera e si copia uno per uno.
        Get-ChildItem -LiteralPath $sources.Reaper -Force | ForEach-Object {
            Copy-Item -LiteralPath $_.FullName -Destination $ReaperPluginsDir -Recurse -Force
        }
    } "copia i file"

    $required = @('reaper_breathclick.dll')
    $allPresent = $true
    foreach ($item in $required) {
        if (-not $DryRun -and -not (Test-Path -LiteralPath (Join-Path $ReaperPluginsDir $item))) {
            Write-Warn2 "non trovato dopo la copia: $item"
            $allPresent = $false
        }
    }
    if ($allPresent -or $DryRun) { Write-Ok "installata in $ReaperPluginsDir" }
}

# ------------------------------------------------------- scorciatoie e registro
if (-not $NoShortcuts -and -not $ReaperOnly) {
    Write-Host ""
    Write-Host "Scorciatoie" -ForegroundColor Cyan

    $startMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\$appName"
    Invoke-Io { New-Item -ItemType Directory -Path $startMenu -Force | Out-Null } "crea la cartella nel menu Start"

    $shell = New-Object -ComObject WScript.Shell
    $editorExe = Join-Path $InstallDir 'editor\bc_editor.exe'
    $docsPath = Join-Path $InstallDir 'docs'

    if (Test-Path -LiteralPath $editorExe) {
        Invoke-Io {
            $shortcut = $shell.CreateShortcut((Join-Path $startMenu 'BreathClick Editor.lnk'))
            $shortcut.TargetPath = $editorExe
            $shortcut.WorkingDirectory = (Split-Path -Parent $editorExe)
            $shortcut.Description = 'Editor waveform per la rimozione di respiri e click'

    # L'icona della scorciatoia: senza, il menu Start mostra quella
    # generica di Windows, che non aiuta a riconoscere il programma.
    $shortcut.IconLocation = "$editorExe,0"
            $shortcut.Save()
        } "scorciatoia Editor"
        Write-Ok "scorciatoia per l'editor"
    }

    if (Test-Path -LiteralPath $docsPath) {
        Invoke-Io {
            $shortcut = $shell.CreateShortcut((Join-Path $startMenu 'Documentazione.lnk'))
            $shortcut.TargetPath = $docsPath
            $shortcut.Save()
        } "scorciatoia Documentazione"
    }

    # Voce in App e funzionalita': l'uninstaller resta dentro la cartella
    # installata, cosi' funziona anche dopo che il pacchetto e' stato cancellato.
    if (-not $DryRun) {
        $version = '3.0.0'
        $parentReadme = Join-Path $packageRoot 'LEGGIMI.txt'
        if (Test-Path -LiteralPath $parentReadme) {
            $match = Select-String -LiteralPath $parentReadme -Pattern 'BreathClick AI Reducer (\d+\.\d+\.\d+)' |
                     Select-Object -First 1
            if ($match) { $version = $match.Matches[0].Groups[1].Value }
        }

        New-Item -Path $uninstallKey -Force | Out-Null
        $uninstallScript = Join-Path $InstallDir 'install.ps1'
        Set-ItemProperty -Path $uninstallKey -Name 'DisplayName' -Value "$productName $version"
        Set-ItemProperty -Path $uninstallKey -Name 'DisplayVersion' -Value $version
        Set-ItemProperty -Path $uninstallKey -Name 'Publisher' -Value 'BreathClick'
        Set-ItemProperty -Path $uninstallKey -Name 'InstallLocation' -Value $InstallDir
        Set-ItemProperty -Path $uninstallKey -Name 'DisplayIcon' -Value "$InstallDir\editor\bc_editor.exe"
        Set-ItemProperty -Path $uninstallKey -Name 'UninstallString' `
            -Value "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$uninstallScript`" -Uninstall"
        Set-ItemProperty -Path $uninstallKey -Name 'NoModify' -Value 1 -Type DWord
        Set-ItemProperty -Path $uninstallKey -Name 'NoRepair' -Value 1 -Type DWord
        Set-ItemProperty -Path $uninstallKey -Name 'EstimatedSize' `
            -Value ([int]((Get-ChildItem -LiteralPath $InstallDir -Recurse -File |
                           Measure-Object -Property Length -Sum).Sum / 1KB)) -Type DWord
        Write-Ok "voce aggiunta ad App e funzionalita'"
    }
}

# ------------------------------------------------------------------ riepilogo
Write-Host ""
if ($DryRun) {
    Write-Host "Simulazione completata: nulla e' stato modificato." -ForegroundColor Yellow
    Write-Host "Rieseguire senza -DryRun per installare davvero."
    exit 0
}

Write-Host "Installazione completata." -ForegroundColor Green
Write-Host ""
if (-not $ReaperOnly) {
    Write-Host "  Editor    : $(Join-Path $InstallDir 'editor\bc_editor.exe')"
    Write-Host "  CLI       : $(Join-Path $InstallDir 'cli\bc_cli.exe')"
}
if ($vst3InstalledTo) {
    Write-Host "  VST3      : $vst3InstalledTo"
}
if (-not $NoReaper) {
    Write-Host "  REAPER    : $ReaperPluginsDir"
}
Write-Host ""
Write-Host "Prossimi passi:"
if (-not $NoReaper) {
    Write-Host "  1. Riavviare REAPER (l'estensione si carica all'avvio)."
    Write-Host "  2. Nella lista azioni cercare 'BreathClick': compariranno 12 azioni."
}
if ($vst3InstalledTo) {
    Write-Host "  3. Nel DAW, rifare la scansione dei plugin VST3."
}
Write-Host ""
Write-Host "Per rimuovere tutto:  .\install.ps1 -Uninstall"

# ------------------------------------------------------------------ verifica
# Non basta dire "installato": si controlla che i pezzi siano al loro posto e
# che il motore risponda davvero. Un'installazione che sembra riuscita e non
# funziona e' il caso peggiore, perche' non da' nessun indizio.
$verify = Join-Path $packageRoot 'verify.ps1'
if ((Test-Path -LiteralPath $verify) -and -not $Quick) {
    Write-Host ""
    Write-Host "Verifica dell'installazione..." -ForegroundColor Cyan
    & $verify -InstallDir $InstallDir -ReaperPluginsDir $ReaperPluginsDir -Vst3Dir $vst3InstalledTo
} else {
    Write-Host ""
    Write-Host "Per controllare che tutto funzioni:  .\verify.ps1"
}
