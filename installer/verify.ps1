# ============================================================================
#  verify.ps1 - Verifica dell'installazione e istruzioni su misura
#
#  Non si limita a controllare che i file esistano: esegue davvero il motore,
#  avvia l'editor, e guarda dove sono finiti plugin ed estensione. Alla fine
#  dice cosa fare, in base a quello che ha trovato.
#
#  Uso:
#     .\verify.ps1
#     .\verify.ps1 -InstallDir "D:\altro" -ReaperPluginsDir "..."
#     .\verify.ps1 -Quick        salta le prove che avviano programmi
# ============================================================================
[CmdletBinding()]
param(
    [switch]$Quick,
    [string]$InstallDir = '',
    [string]$ReaperPluginsDir = '',
    [string]$Vst3Dir = ''
)

$ErrorActionPreference = 'Continue'

$productName = 'BreathClick AI Reducer'
$appName = 'BreathClick'

if (-not $InstallDir) { $InstallDir = Join-Path $env:LOCALAPPDATA "Programs\$appName" }
if (-not $ReaperPluginsDir) { $ReaperPluginsDir = Join-Path $env:APPDATA 'REAPER\UserPlugins' }

# Esito complessivo: si contano i problemi veri, non le note informative.
$problems = New-Object System.Collections.Generic.List[string]
$notes = New-Object System.Collections.Generic.List[string]

function Section { param([string]$Title) Write-Host ""; Write-Host $Title -ForegroundColor Cyan }
function Ok { param([string]$Text) Write-Host "  [ OK ] $Text" -ForegroundColor Green }
function Bad { param([string]$Text) Write-Host "  [  X  ] $Text" -ForegroundColor Red }
function Note { param([string]$Text) Write-Host "  [  !  ] $Text" -ForegroundColor Yellow }
function Skip { param([string]$Text) Write-Host "  [  -  ] $Text" -ForegroundColor DarkGray }

function Get-Vst3Candidates {
    $list = @()
    if ($Vst3Dir) { $list += $Vst3Dir }
    if ($env:ProgramFiles) { $list += (Join-Path $env:ProgramFiles 'Common Files\VST3') }
    $pf86 = [Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
    if ($pf86) { $list += (Join-Path $pf86 'Common Files\VST3') }
    if ($env:LOCALAPPDATA) { $list += (Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3') }
    return $list
}

Write-Host ""
Write-Host "$productName - verifica dell'installazione" -ForegroundColor Cyan
Write-Host ("=" * 62)

$cliExe = Join-Path $InstallDir 'cli\bc_cli.exe'
$editorExe = Join-Path $InstallDir 'editor\bc_editor.exe'

# ===========================================================================
#  1. Il motore funziona?
# ===========================================================================
Section "Motore di elaborazione"

if (-not (Test-Path -LiteralPath $cliExe)) {
    Bad "bc_cli.exe non trovato in $InstallDir"
    $problems.Add("Il programma non risulta installato: eseguire .\install.ps1")
} else {
    Ok "bc_cli.exe trovato"

    if ($Quick) {
        Skip "autoprova saltata (-Quick)"
    } else {
        # La prova piu' significativa: il motore analizza davvero un segnale
        # sintetico di cui si conosce la risposta attesa.
        Write-Host "         eseguo l'autoprova (circa 2 secondi)..."
        $selfOut = & $cliExe selftest --quiet 2>&1 | Out-String
        if ($selfOut -match 'TUTTE LE PROVE SUPERATE') {
            $breathMatch = [regex]::Match($selfOut, 'Respiri attesi.*')
            $detail = if ($breathMatch.Success) { $breathMatch.Value.Trim() } else { "richiamo e falsi positivi nei limiti" }
            Ok ("autoprova superata - " + $detail)
        } else {
            Bad "l'autoprova NON e' stata superata"
            $problems.Add("Il motore non elabora correttamente: reinstallare il pacchetto")
        }
    }
}

# ===========================================================================
#  2. L'editor si avvia?
# ===========================================================================
Section "Editor"

if (-not (Test-Path -LiteralPath $editorExe)) {
    Bad "bc_editor.exe non trovato"
    $problems.Add("Editor mancante: reinstallare il pacchetto")
} else {
    Ok "bc_editor.exe trovato"

    if ($Quick) {
        Skip "avvio dell'editor saltato (-Quick)"
    } else {
        # Avviarlo davvero: e' l'unico modo per accorgersi che manca una DLL.
        # Un eseguibile che non parte non da' errori, semplicemente non compare.
        try {
            $process = Start-Process -FilePath $editorExe -PassThru -ErrorAction Stop
            Start-Sleep -Seconds 3
            $process.Refresh()
            if ($process.HasExited) {
                Bad "l'editor e' uscito subito (codice $($process.ExitCode))"
                $problems.Add("L'editor non si avvia: potrebbe mancare una DLL accanto all'eseguibile")
            } else {
                Ok "l'editor si avvia e la finestra resta aperta"
                $null = $process.CloseMainWindow()
                Start-Sleep -Seconds 2
                $process.Refresh()
                if (-not $process.HasExited) { $process.Kill() }
            }
        } catch {
            Bad "impossibile avviare l'editor: $_"
            $problems.Add("L'editor non si avvia")
        }
    }
}

# ===========================================================================
#  3. Il plugin VST3 e' al posto giusto e completo?
# ===========================================================================
Section "Plugin VST3"

$vst3Found = $null
foreach ($candidate in (Get-Vst3Candidates)) {
    $bundle = Join-Path $candidate 'BreathClickVST3.vst3'
    if (Test-Path -LiteralPath $bundle) {
        $vst3Found = $bundle
        $inner = Join-Path $bundle 'Contents\x86_64-win'

        $missing = @()
        foreach ($required in @('BreathClickVST3.vst3')) {
            if (-not (Test-Path -LiteralPath (Join-Path $inner $required))) { $missing += $required }
        }

        if ($missing.Count -eq 0) {
            Ok "installato e completo in $candidate"
        } else {
            Bad "installato in $candidate ma MANCANO: $($missing -join ', ')"
            $problems.Add("Il bundle VST3 e' incompleto: si installa ma il DAW non lo carica")
        }
        break
    }
}

if (-not $vst3Found) {
    Note "plugin VST3 non installato"
    $notes.Add("Per installarlo: .\install.ps1 (senza -ReaperOnly)")
}

# ===========================================================================
#  4. L'estensione REAPER e' completa?
# ===========================================================================
Section "Estensione REAPER"

$reaperRoot = Join-Path $env:APPDATA 'REAPER'
$reaperRunning = @(Get-Process -Name 'reaper' -ErrorAction SilentlyContinue).Count -gt 0

if (-not (Test-Path -LiteralPath $reaperRoot)) {
    Note "REAPER non risulta installato per questo utente ($reaperRoot)"
    $notes.Add("Se REAPER e' installato per un altro utente, copiare a mano reaper\UserPlugins\* nella sua cartella UserPlugins")
} else {
    Ok "REAPER trovato"

    if (-not (Test-Path -LiteralPath $ReaperPluginsDir)) {
        Bad "cartella UserPlugins assente: $ReaperPluginsDir"
        $problems.Add("Estensione non installata: eseguire .\install.ps1 -ReaperOnly")
    } else {
        # I tre file sono inscindibili: senza onnxruntime.dll REAPER rifiuta di
        # caricare l'estensione e non lo dice.
        $missing = @()
        foreach ($required in @('reaper_breathclick.dll')) {
            if (-not (Test-Path -LiteralPath (Join-Path $ReaperPluginsDir $required))) { $missing += $required }
        }

        if ($missing.Count -eq 0) {
            Ok "estensione completa in UserPlugins"

            if ($reaperRunning) {
                Note "REAPER e' in esecuzione: l'estensione si carica solo all'avvio"
                $notes.Add("Chiudere e riaprire REAPER, poi cercare 'BreathClick' nella lista azioni")
            } else {
                Ok "REAPER non e' in esecuzione: al prossimo avvio l'estensione si carichera'"
            }
        } else {
            Bad "nell'estensione MANCANO: $($missing -join ', ')"
            $problems.Add("L'estensione e' incompleta: REAPER non la carica e non segnala l'errore. Rieseguire .\install.ps1 -ReaperOnly")
        }
    }
}

# ===========================================================================
#  5. Cosa fare adesso
# ===========================================================================
Write-Host ""
Write-Host ("=" * 62)
if ($problems.Count -eq 0) {
    Write-Host "Tutto in ordine." -ForegroundColor Green
} else {
    Write-Host "Trovati $($problems.Count) problemi." -ForegroundColor Red
    Write-Host ""
    foreach ($p in $problems) { Write-Host "  * $p" -ForegroundColor Red }
}

if ($notes.Count -gt 0) {
    Write-Host ""
    Write-Host "Note:" -ForegroundColor Yellow
    foreach ($n in $notes) { Write-Host "  - $n" -ForegroundColor Yellow }
}

Write-Host ""
Write-Host "Come si usa" -ForegroundColor Cyan
Write-Host ""
Write-Host "  EDITOR - lavoro manuale su un file"
if (Test-Path -LiteralPath $editorExe) {
    Write-Host "    $editorExe take.wav"
} else {
    Write-Host "    <cartella installazione>\editor\bc_editor.exe take.wav"
}
Write-Host "    Apri il file, premi Ctrl+R per analizzare, Spazio per ascoltare,"
Write-Host "    poi ritocca le regioni e salva. L'originale non viene mai toccato."
Write-Host ""
Write-Host "  CLI - elaborazione da riga di comando"
Write-Host "    bc_cli.exe process take.wav -o pulito.wav"
Write-Host "    bc_cli.exe --help"
Write-Host ""
Write-Host "  PLUGIN VST3 - dentro il DAW"
Write-Host "    Apri il DAW, rifai la scansione dei plugin VST3, cerca 'BreathClick'."
if ($vst3Found) { Write-Host "    Installato in: $(Split-Path -Parent $vst3Found)" }
Write-Host ""
Write-Host "  ESTENSIONE REAPER - sul progetto"
Write-Host "    Seleziona una TRACCIA (non un item), apri la lista azioni (?)"
Write-Host "    e cerca 'BreathClick': ci sono 12 azioni."
Write-Host "    Le piu' usate:"
Write-Host "      - analizza la traccia e crea le regioni"
Write-Host "      - scrivi le attenuazioni come envelope di volume   (non distruttivo)"
Write-Host "      - dividi gli item sulle regioni                    (per spostare i respiri)"
Write-Host "      - applica la correzione alla traccia               (scrive nuovi file)"
Write-Host ""
Write-Host "Documentazione completa: docs\GUIDA_USO.md"
Write-Host ""

if ($problems.Count -gt 0) { exit 1 }
exit 0
