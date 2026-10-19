# ============================================================================
#  deploy_reaper.ps1 - Aggiorna gli script BreathClick in REAPER
#
#  PERCHE' ESISTE
#  -------------
#  Gli script che REAPER ha in elenco azioni puntano a una cartella
#  (di solito %APPDATA%\REAPER\Scripts\BreathClick). Aggiornare il repository
#  NON aggiorna quella cartella: questo script la riallinea, facendo prima un
#  backup. Non tocca le impostazioni utente della configurazione: sostituisce
#  solo C.cli (e C.annotazioni se richiesto) e aggiunge le chiavi nuove.
#
#  USO
#  ---
#     .\deploy_reaper.ps1 -Prova                 mostra cosa farebbe
#     .\deploy_reaper.ps1                        aggiorna la cartella REAPER
#     .\deploy_reaper.ps1 -Build                 prima compila
#     .\deploy_reaper.ps1 -Dest <cartella>       destinazione diversa
#     .\deploy_reaper.ps1 -Cli <bc_cli.exe>      CLI diversa
#
#  Dopo: in REAPER le azioni esistenti (che puntano a BreathClick/...) usano i
#  file nuovi. La prima volta vanno caricate anche le tre azioni nuove:
#  AnalizzaTraccia, Annota, Diagnostica.
# ============================================================================

[CmdletBinding()]
param(
    [string]$Dest = (Join-Path $env:APPDATA 'REAPER\Scripts\BreathClick'),
    [string]$Cli = '',
    [string]$Annotazioni = '',
    [switch]$Build,
    [switch]$Prova
)

$ErrorActionPreference = 'Stop'
$radice = $PSScriptRoot
$sorgente = Join-Path $radice 'reaper_lua'

Write-Host ""
Write-Host "BreathClick - aggiornamento script REAPER" -ForegroundColor Cyan
Write-Host "  da : $sorgente"
Write-Host "  a  : $Dest"
if ($Prova) { Write-Host "  MODALITA' PROVA: non scrivo niente" -ForegroundColor Yellow }

if ($Build) {
    Write-Host ""
    Write-Host "  compilazione..." -ForegroundColor Cyan
    & (Join-Path $radice 'build.ps1')
    if ($LASTEXITCODE -ne 0) { throw "compilazione fallita" }
}

if (-not $Cli) { $Cli = Join-Path $radice 'build\bin\Release\bc_cli.exe' }
if (-not (Test-Path $sorgente)) { throw "non trovo la cartella reaper_lua: $sorgente" }
if (-not $Prova -and -not (Test-Path $Cli)) {
    throw "non trovo la CLI: $Cli (compila prima con .\build.ps1, oppure usa -Cli)"
}
if (-not $Prova -and -not (Test-Path $Dest)) {
    New-Item -ItemType Directory -Path $Dest -Force | Out-Null
}

# ---------------------------------------------------------------------------
#  Backup di quello che c'e' gia'
# ---------------------------------------------------------------------------
if (-not $Prova -and (Test-Path $Dest)) {
    $vecchi = @(Get-ChildItem $Dest -Filter '*.lua' -File -ErrorAction SilentlyContinue)
    if ($vecchi.Count -gt 0) {
        $backup = Join-Path $Dest ('backup_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
        New-Item -ItemType Directory -Path $backup -Force | Out-Null
        foreach ($f in $vecchi) { Copy-Item $f.FullName (Join-Path $backup $f.Name) -Force }
        Write-Host "  backup: $backup" -ForegroundColor DarkGray
    }
}

# ---------------------------------------------------------------------------
#  Script
# ---------------------------------------------------------------------------
$scriptCopiati = @()
foreach ($f in (Get-ChildItem $sorgente -Filter '*.lua' -File)) {
    if ($f.Name -eq 'BreathClick_config.lua') { continue }
    if (-not $Prova) { Copy-Item $f.FullName (Join-Path $Dest $f.Name) -Force }
    $scriptCopiati += $f.Name
}

$leggimi = Join-Path $sorgente 'LEGGIMI.txt'
if (Test-Path $leggimi) {
    if (-not $Prova) { Copy-Item $leggimi (Join-Path $Dest 'LEGGIMI.txt') -Force }
}

Write-Host ("  script aggiornati: " + $scriptCopiati.Count) -ForegroundColor Green
foreach ($n in $scriptCopiati) { Write-Host "    $n" -ForegroundColor DarkGray }

# ---------------------------------------------------------------------------
#  Configurazione: conserva le impostazioni, aggiorna i percorsi e le chiavi
# ---------------------------------------------------------------------------
$configDest = Join-Path $Dest 'BreathClick_config.lua'
if (Test-Path $configDest) {
    $testo = [System.IO.File]::ReadAllText($configDest)
} else {
    $testo = [System.IO.File]::ReadAllText((Join-Path $sorgente 'BreathClick_config.lua'))
}

$cliReplacement = "C.cli = [[$($Cli -replace '\$', '$$')]]"
$testo = $testo -replace 'C\.cli\s*=\s*\[\[.*?\]\]', $cliReplacement

if ($Annotazioni) {
    $annReplacement = "C.annotazioni = [[$($Annotazioni -replace '\$', '$$')]]"
    $testo = $testo -replace 'C\.annotazioni\s*=\s*\[\[.*?\]\]', $annReplacement
}

if ($testo -notmatch 'C\.proposte_larghe') {
    $aggiunta = "`r`n-- Aggiunta dall'aggiornamento: candidati larghi (solo con AI).`r`n" +
                "C.proposte_larghe = false`r`n" + '$1'
    $testo = $testo -replace '(\r?\nreturn C\s*)$', $aggiunta
}
if ($testo -notmatch 'C\.annota_tipo') {
    $aggiunta = "`r`n-- Aggiunta dall'aggiornamento: tipo predefinito di BreathClick_Annota.`r`n" +
                "C.annota_tipo = `"fiato`"`r`n" + '$1'
    $testo = $testo -replace '(\r?\nreturn C\s*)$', $aggiunta
}

if (-not $Prova) {
    [System.IO.File]::WriteAllText($configDest, $testo,
        (New-Object System.Text.UTF8Encoding($false)))
}
Write-Host "  configurazione aggiornata (C.cli = $Cli)" -ForegroundColor Green

if ($testo -notmatch 'C\.rileva_click') {
    $aggiunta = "`r`n-- Aggiunta dall'aggiornamento: click esclusi dall'analisi (default).`r`n" +
                "C.rileva_click = false`r`n" + '$1'
    $testo = $testo -replace '(\r?\nreturn C\s*)$', $aggiunta
}

# ---------------------------------------------------------------------------
#  Cosa fare in REAPER
# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "  In REAPER:" -ForegroundColor Yellow
Write-Host "    1. per il pannello basta BreathClick_Main.lua: Annota, Diagnostica,"
Write-Host "       Esporta correzioni e Addestra sono DENTRO il pannello."
Write-Host "    2. le azioni separate (AnalizzaTraccia, Annota, Diagnostica) sono"
Write-Host "       opzionali: caricarle solo se vuoi una scorciatoia."
Write-Host "    3. riavvia REAPER (o chiudi/riapri il pannello) per ricaricare la lib."
Write-Host ""
Write-Host "  Fatto." -ForegroundColor Green
Write-Host ""
