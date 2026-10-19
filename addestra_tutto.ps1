# ============================================================================
#  addestra_tutto.ps1 - Dataset, addestramento, profilo "auto"
#
#  Lo chiama il pannello REAPER ("Addestra e installa modello") ma si puo'
#  lanciare anche a mano:
#     .\addestra_tutto.ps1
#
#  Fa tre cose, in ordine:
#    1. addestra_estrai_dataset.py  (candidati C++ + etichette)
#    2. addestra_rete.py            (rete + pesi_rete.json + rete.json)
#    3. installa_modello.py         (models\auto\rete.json + manifest)
#  Non ricompila: il profilo "auto" si seleziona dal menu Modello.
# ============================================================================

$ErrorActionPreference = 'Stop'

$radice = 'K:\AI\Auto_Editing'
$python = Join-Path $radice 'python_win\python.exe'
$strumenti = Join-Path $radice 'AI_Fiati\strumenti'
$lavoro = Join-Path $radice 'AI_Fiati\_lavoro\modello'

if (-not (Test-Path $python)) {
    Write-Host "Python non trovato: $python" -ForegroundColor Red
    exit 1
}

Write-Host "1/3  dataset..." -ForegroundColor Cyan
& $python (Join-Path $strumenti 'addestra_estrai_dataset.py')
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host "2/3  rete..." -ForegroundColor Cyan
& $python (Join-Path $strumenti 'addestra_rete.py')
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host "3/3  profilo auto..." -ForegroundColor Cyan
& $python (Join-Path $strumenti 'installa_modello.py') --nome auto --rete (Join-Path $lavoro 'rete.json')
exit $LASTEXITCODE
