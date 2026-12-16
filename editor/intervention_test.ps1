# SPDX-License-Identifier: MPL-2.0
# ============================================================================
#  intervention_test.ps1 — collaudo GUI degli interventi manuali e delle
#  modalita' regione (Taglia/Dimezza/Attenua/Silenzia/Ripristina/Anteprima).
#
#  Verifica che i pulsanti di intervento funzionino davvero sulla GUI:
#  cliccano una regione, applicano l'intervento, aggiornano pannello e
#  contatori, generano l'anteprima e la ripristinano. Nessun processo resta
#  appeso: la finestra viene chiusa a fine test.
# ============================================================================
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'test_window.ps1')

$root = Split-Path -Parent $PSScriptRoot
$testBin = if ($env:BC_TEST_BIN) { $env:BC_TEST_BIN } else { Join-Path $root 'build\bin\Release' }
$studio = Join-Path $testBin 'bc_studio.exe'
$gen = Join-Path $testBin 'bc_cli.exe'
$work = Join-Path $env:TEMP 'bc_intervention_test'
if (Test-Path -LiteralPath $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force $work | Out-Null

if (-not (Test-Path -LiteralPath $studio)) { throw "bc_studio.exe non trovato: $studio" }
if (-not (Test-Path -LiteralPath $gen)) { throw "bc_cli.exe non trovato: $gen" }

$wav = Join-Path $work 'fixture.wav'
& $gen gen-test $wav --quiet 2>&1 | Out-Null
if (-not (Test-Path -LiteralPath $wav)) { throw 'WAV di prova non generato' }

# Due respiri noti 1 s: region 0 = 1.0-2.0 s, region 1 = 3.0-4.0 s.
$session = [ordered]@{
    schema = 2
    source = $wav
    source_relative = ''
    reduction_db = -12.0
    fade_ms = 15.0
    master_gain_db = 0.0
    regions = @(
        [ordered]@{ kind = 0; start = 48000; end = 96000; reduction_db = -12.0;
                    enabled = $true; approved = $true; from_detection = $true;
                    edit_mode = 0; keep_fraction = 0.5; fade_ms = 15.0;
                    safety_margin_ms = 0.0; decision_source = 'automatic';
                    classification = 'dsp'; training_eligible = $false },
        [ordered]@{ kind = 0; start = 144000; end = 192000; reduction_db = -12.0;
                    enabled = $true; approved = $true; from_detection = $true;
                    edit_mode = 0; keep_fraction = 0.5; fade_ms = 15.0;
                    safety_margin_ms = 0.0; decision_source = 'automatic';
                    classification = 'dsp'; training_eligible = $false }
    )
    corrections = @()
    events = @()
}
$sessionPath = Join-Path $work 'fixture.bcnstudio.json'
$session | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $sessionPath -Encoding UTF8

Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class IntGui {
    [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll")] public static extern IntPtr SendMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr p, EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
    public delegate bool EnumProc(IntPtr h, IntPtr l);
}
"@

$script:pass = 0
$script:fail = 0
function Check($name, $ok, $detail = '') {
    if ($ok) { $script:pass++; Write-Host ("  [ OK ] " + $name) -ForegroundColor Green }
    else { $script:fail++; Write-Host ("  [  X  ] " + $name + $(if ($detail) { " -- $detail" })) -ForegroundColor Red }
}
function TextOf($hwnd) {
    $sb = New-Object System.Text.StringBuilder 512
    [void][IntGui]::GetWindowTextW($hwnd, $sb, 512)
    return $sb.ToString()
}
function PanelHas($panel, $needle) {
    $items = New-Object System.Collections.ArrayList
    $callback = [IntGui+EnumProc]{
        param($hwnd, $unused)
        $text = TextOf $hwnd
        if ($text.Length -gt 0) { [void]$items.Add($text) }
        return $true
    }
    [void][IntGui]::EnumChildWindows($panel, $callback, [IntPtr]::Zero)
    foreach ($text in $items) { if ($text -like "*$needle*") { return $true } }
    return $false
}
function Msg($hwnd, $code, $w = 0) {
    return [int64][IntGui]::SendMessageW($hwnd, $code, [IntPtr]$w, [IntPtr]0)
}
function XForSeconds($seconds) {
    $frame = [int64]($seconds * 48000)
    return [int][IntGui]::SendMessageW($GLOBAL:view, 0x8065, [IntPtr]$frame, [IntPtr]0)
}
function ClickWave($view, $x, $y = 100) {
    $lp = [IntPtr](($x -band 0xFFFF) -bor (($y -band 0xFFFF) -shl 16))
    [void][IntGui]::SendMessageW($view, 0x0201, [IntPtr]1, $lp)
    [void][IntGui]::SendMessageW($view, 0x0202, [IntPtr]0, $lp)
    Start-Sleep -Milliseconds 120
}
function Command($id) {
    [void][IntGui]::PostMessageW($script:hwnd, 0x0111, [IntPtr]$id, [IntPtr]0)
    Start-Sleep -Milliseconds 250
}
function StatusText { return TextOf ([IntGui]::GetDlgItem($script:hwnd, 2109)) }

# --- avvio -----------------------------------------------------------------
$proc = Start-Process -WindowStyle Normal -FilePath $studio -ArgumentList @('--session', "`"$sessionPath`"") -PassThru
$script:hwnd = [IntPtr]::Zero
$script:procId = $proc.Id
$script:hwnd = Wait-BcEditorWindow -Process $proc
Start-Sleep -Milliseconds 700

$view = [IntGui]::GetDlgItem($script:hwnd, 2000)
$panel = [IntGui]::GetDlgItem($script:hwnd, 3201)
$GLOBAL:view = $view
Check 'forma d onda e pannello presenti' ($view -ne [IntPtr]::Zero -and $panel -ne [IntPtr]::Zero)

# --- i pulsanti Anteprima/Applica esistono sulla barra ---------------------
$previewBtn = [IntGui]::GetDlgItem($script:hwnd, 1208)
$applyBtn = [IntGui]::GetDlgItem($script:hwnd, 1209)
Check 'pulsante Anteprima presente' ($previewBtn -ne [IntPtr]::Zero)
Check 'pulsante Applica presente' ($applyBtn -ne [IntPtr]::Zero)
Check 'pulsante Anteprima abilitato' ([IntGui]::IsWindowEnabled($previewBtn))
Check 'pulsante Applica abilitato' ([IntGui]::IsWindowEnabled($applyBtn))

# --- stato iniziale: 2 regioni, nessuna manuale ----------------------------
Check 'due regioni caricate' ((Msg $script:hwnd 0x812D) -eq 2) "regioni=$(Msg $script:hwnd 0x812D)"
Check 'nessuna regione manuale iniziale' (PanelHas $panel 'Manuali 0')

# --- Taglia manuale sulla prima regione (senza selezione temporale) --------
ClickWave $view (XForSeconds 1.5)
Check 'clic seleziona la prima regione' ((Msg $script:hwnd 0x8132) -eq 0) "selected=$(Msg $script:hwnd 0x8132)"
$undoBefore = Msg $script:hwnd 0x8133
Command 2504                        # kManualCut
$status = StatusText
Check 'Taglia manuale applica l intervento' ($status -like '*intervento manuale*') "stato=$status"
Check 'Taglia aggiunge una regione manuale' ((Msg $script:hwnd 0x812D) -eq 3) "regioni=$(Msg $script:hwnd 0x812D)"
Check 'contatore Manuali sale a 1' (PanelHas $panel 'Manuali 1')
Check 'pannello mostra Intervento manuale selezionato' (PanelHas $panel 'Intervento manuale selezionato')
Check 'Taglia consuma un Undo' ((Msg $script:hwnd 0x8133) -eq ($undoBefore + 1))

# --- Ripristina la regione appena tagliata (selezione = regione manuale) ---
Command 2506                        # kManualRestore
$status = StatusText
Check 'Ripristina rimuove interventi manuali' ($status -like '*interventi manuali rimossi*') "stato=$status"
Check 'regioni tornano a 2 dopo ripristino' ((Msg $script:hwnd 0x812D) -eq 2) "regioni=$(Msg $script:hwnd 0x812D)"
Check 'contatore Manuali torna a 0' (PanelHas $panel 'Manuali 0')

# --- Dimezza manuale sulla seconda regione ---------------------------------
ClickWave $view (XForSeconds 3.5)
Command 2505                        # kManualHalve
$status = StatusText
Check 'Dimezza manuale applicata' ($status -like '*intervento manuale*') "stato=$status"
Check 'Dimezza aggiunge regione manuale' ((Msg $script:hwnd 0x812D) -eq 3) "regioni=$(Msg $script:hwnd 0x812D)"
Check 'contatore Manuali sale a 1' (PanelHas $panel 'Manuali 1')
Command 2506                        # ripristina il dimezzamento
Check 'ripristino dimezza riporta a 2' ((Msg $script:hwnd 0x812D) -eq 2) "regioni=$(Msg $script:hwnd 0x812D)"

# --- Silenzia manuale ------------------------------------------------------
ClickWave $view (XForSeconds 1.5)
Command 2503                        # kManualSilence
$status = StatusText
Check 'Silenzia manuale applicata' ($status -like '*intervento manuale*') "stato=$status"
Check 'Silenzia aggiunge regione manuale' ((Msg $script:hwnd 0x812D) -eq 3) "regioni=$(Msg $script:hwnd 0x812D)"
Command 2506                        # ripristina
Check 'ripristino silenzia riporta a 2' ((Msg $script:hwnd 0x812D) -eq 2) "regioni=$(Msg $script:hwnd 0x812D)"

# --- Modalita' regione: Taglia / Dimezza / Attenua -------------------------
ClickWave $view (XForSeconds 1.5)
Command 1316                        # kRegionModeCut
$status = StatusText
Check 'modalita Taglia su eventi' ($status -like '*modalita*Taglia*') "stato=$status"
Check 'messaggio suggerisce Anteprima/Applica' ($status -like '*Anteprima*') "stato=$status"
Check 'pannello mostra Intervento: Taglia' (PanelHas $panel 'Intervento: Taglia')

Command 1317                        # kRegionModeHalve
$status = StatusText
Check 'modalita Dimezza su eventi' ($status -like '*modalita*Dimezza*') "stato=$status"
Check 'pannello mostra Intervento: Dimezza' (PanelHas $panel 'Intervento: Dimezza')

Command 1315                        # kRegionModeAttenuate
$status = StatusText
Check 'modalita Attenua su eventi' ($status -like '*modalita*Attenua*') "stato=$status"
Check 'pannello mostra Intervento: Attenua' (PanelHas $panel 'Intervento: Attenua')

# --- Anteprima: genera e verifica che differisca dal documento ------------
Command 1208                        # kStudioPreview
$status = StatusText
Check 'anteprima pronta' ($status -like '*anteprima pronta*') "stato=$status"
Check 'flag anteprima attivo' ((Msg $script:hwnd 0x8140) -eq 1) "hasPreview=$(Msg $script:hwnd 0x8140)"
$previewFrames = Msg $script:hwnd 0x8141
Check 'anteprima ha una durata valida' ($previewFrames -gt 0) "frames=$previewFrames"

# Confronta un campione dell anteprima con quello del documento: la regione
# attenuata deve produrre un campione diverso (l attenuazione cambia il PCM).
$sampleFrame = 72000   # dentro la prima regione (48000-96000)
$previewSample = Msg $script:hwnd 0x8142 $sampleFrame
$docSample = Msg $script:hwnd 0x8143 $sampleFrame
Check 'anteprima differisce dal documento nella regione' ($previewSample -ne $docSample) "preview=$previewSample doc=$docSample"

# --- chiusura pulita -------------------------------------------------------
[void][IntGui]::PostMessageW($script:hwnd, 0x0010, [IntPtr]0, [IntPtr]0)  # WM_CLOSE
Start-Sleep -Milliseconds 500
$proc.Refresh()
Check 'la finestra si chiude senza crash' $proc.HasExited

Write-Host ''
Write-Host "INTERVENTION TEST: $($script:pass) OK, $($script:fail) falliti"
if ($script:fail -gt 0) { exit 1 }
Remove-Item -Recurse -Force $work
exit 0