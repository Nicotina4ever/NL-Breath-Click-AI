# Test GUI BreathClick Studio (Windows, senza REAPER).
# Automazione Win32: analizza, verifica che Taglia sia bloccata su proposti,
# approva in gruppo, imposta Taglia, genera anteprima, riapre una sessione.
# Non esporta file e non apre dialoghi di salvataggio.
param(
    [string]$Exe = '',
    [string]$Wav = '',
    [string]$Session = ''
)
$projectRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$workspaceRoot = Split-Path $projectRoot -Parent
$workRoot = Join-Path $workspaceRoot 'AI_Fiati\_lavoro\breathclick_studio\2026-10-21'
if (-not $Exe) { $Exe = Join-Path $projectRoot 'build\bin\Release\bc_studio.exe' }
if (-not $Wav) { $Wav = Join-Path $workRoot 'input\1919.wav' }
if (-not $Session) { $Session = Join-Path $workRoot 'review_1919_final\1919.review.bcnstudio.json' }
$ErrorActionPreference = "Stop"
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class BreathClickGuiTest {
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr h, EnumProc p, IntPtr l);
    public delegate bool EnumProc(IntPtr h, IntPtr l);
}
"@

function Read-Status([IntPtr]$Handle) {
    $items = New-Object System.Collections.Generic.List[string]
    $callback = [BreathClickGuiTest+EnumProc]{
        param($child, $unused)
        $text = New-Object System.Text.StringBuilder 2048
        [BreathClickGuiTest]::GetWindowText($child, $text, 2048) | Out-Null
        if ($text.Length -gt 0) { $items.Add($text.ToString()) }
        return $true
    }
    [BreathClickGuiTest]::EnumChildWindows($Handle, $callback, [IntPtr]::Zero) | Out-Null
    return ($items -join "`n")
}

function Send-Command([IntPtr]$Handle, [int]$Command) {
    [BreathClickGuiTest]::PostMessage($Handle, 0x0111, [IntPtr]$Command, [IntPtr]::Zero) | Out-Null
    Start-Sleep -Milliseconds 350
}

$process = Start-Process -FilePath $Exe -ArgumentList @($Wav) -PassThru
try {
    Start-Sleep -Seconds 3
    $process.Refresh()
    $handle = $process.MainWindowHandle
    if ($handle -eq [IntPtr]::Zero) { throw "finestra principale non trovata" }

    Send-Command $handle 1200          # Analizza
    $status = Read-Status $handle
    if ($status -notmatch "approvati: 0/") { throw "analisi non proposta: $status" }

    Send-Command $handle 1322          # Seleziona tutti
    Send-Command $handle 1316          # Taglia su non approvati: deve essere bloccata
    $status = Read-Status $handle
    if ($status -notmatch "non approvati") { throw "Taglia non bloccata: $status" }

    Send-Command $handle 1324          # Approva tutti i proposti
    Send-Command $handle 1316          # Taglia su tutti gli approvati
    Send-Command $handle 1208          # Anteprima
    Start-Sleep -Seconds 1
    $status = Read-Status $handle
    if ($status -notmatch "approvati: 3/3") { throw "gruppo non approvato: $status" }
    if ($status -notmatch "anteprima pronta") { throw "anteprima assente: $status" }

    # Riapertura sessione in una seconda istanza.
    $second = Start-Process -FilePath $Exe -ArgumentList @("--session", $Session) -PassThru
    Start-Sleep -Seconds 3
    $second.Refresh()
    $status2 = Read-Status $second.MainWindowHandle
    if ($status2 -notmatch "sessione aperta") { throw "sessione non aperta: $status2" }
    if ($status2 -notmatch "approvati: 2/3") { throw "rifiuto non conservato: $status2" }
    if (-not $second.HasExited) { Stop-Process -Id $second.Id -Force }

    $result = @{
        analysis = "approvati: 0/3"
        blocked_cut = "Taglia/Dimezza bloccata su non approvati"
        group_approval = "approvati: 3/3"
        preview = "anteprima pronta"
        session_reopen = "sessione aperta, approvati: 2/3"
        status = $status
        status_session = $status2
    }
    $result | ConvertTo-Json | Set-Content -Path (Join-Path $PSScriptRoot "gui_smoke_result.json") -Encoding UTF8
    Write-Host "GUI SMOKE OK"
    $result | ConvertTo-Json
}
finally {
    if (-not $process.HasExited) { Stop-Process -Id $process.Id -Force }
}
