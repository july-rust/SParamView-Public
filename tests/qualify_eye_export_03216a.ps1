# 032_16A: run the already-built QA executables, never rebuild or replace failures.
param(
  [Parameter(Mandatory=$true)][string]$Bundle,
  [Parameter(Mandatory=$true)][string]$Evidence,
  [Parameter(Mandatory=$true)][string[]]$Platforms
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$bundlePath = (Resolve-Path $Bundle).Path
New-Item -ItemType Directory -Force $Evidence | Out-Null
$evidencePath = (Resolve-Path $Evidence).Path
$env:PATH = $bundlePath + ';' + (Join-Path $bundlePath 'tests') + ';' + $env:PATH
$env:QT_PLUGIN_PATH = $bundlePath
$env:SPARAMVIEW_EYE_CSV_TIMING = '1'
$env:SPARAMVIEW_EYE_PNG_TIMING = '1'
Remove-Item Env:SPARAMVIEW_ANALYSIS_CAPTURE_DIR -ErrorAction SilentlyContinue
Remove-Item Env:SPARAMVIEW_EYE_EXPORT_EVIDENCE -ErrorAction SilentlyContinue
$exe = Join-Path $bundlePath 'tests/si_channel_gui_tests.exe'
$workspace = Join-Path $bundlePath 'tests/si_workspace_tests.exe'
$arch = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
$sha = (Get-FileHash $exe -Algorithm SHA256).Hash
$workspaceSha = (Get-FileHash $workspace -Algorithm SHA256).Hash
$results = @()
foreach ($qpa in $Platforms) {
  $env:QT_QPA_PLATFORM = $qpa
  $csvAboveTarget = @{ild_csv=0; icn_csv=0}
  $env:SPARAMVIEW_CSV_THREE_ROUNDS = '1'
  foreach ($round in 1..3) {
    $log = Join-Path $evidencePath "channel-$qpa-$round.log"
    & $exe 2>&1 | Tee-Object -FilePath $log
    $code = $LASTEXITCODE
    $lines = @(Get-Content $log)
    $measurements = @($lines | Where-Object { $_ -match '032_13_GUI stage=eye_(csv|png)' })
    $failed = @($measurements | Where-Object { $_ -notmatch 'verdict=PASS' })
    $missing = @()
    foreach ($grid in @('8192_32','32768_32','32768_64','65536_32','65536_128')) {
      foreach ($format in @('csv','png')) {
        $label = "stage=eye_${format}_$grid "
        if (-not ($measurements | Where-Object { $_ -match [regex]::Escape($label) })) { $missing += $label }
      }
    }
    if ($qpa -eq 'windows') {
      foreach ($stage in @('ild_csv','icn_csv')) {
        $sample = @($lines | Where-Object { $_ -match "032_13_GUI stage=$stage qt_platform=windows " })
        if ($sample.Count -ne 1 -or $sample[0] -notmatch ' above_target=[01] verdict=PASS') {
          $missing += "invalid or missing $stage"
        } elseif ($sample[0] -match ' above_target=1 ') {
          $csvAboveTarget[$stage]++
          Write-Warning "$stage exceeded 200 ms in round $round"
          if ($csvAboveTarget[$stage] -gt 1) { $failed += $sample }
        }
      }
    }
    $qpaMismatch = @($measurements | Where-Object { $_ -notmatch "qt_platform=$qpa " })
    $valid = $code -eq 0 -and $failed.Count -eq 0 -and $missing.Count -eq 0 -and $qpaMismatch.Count -eq 0 -and
      ((Get-FileHash $exe -Algorithm SHA256).Hash -eq $sha) -and
      ($lines -match '032_15_FUNCTIONAL_ASSERTIONS_COMPLETE').Count -gt 0
    $results += [pscustomobject]@{kind='channel';architecture=$arch;qpa=$qpa;round=$round;sha256=$sha;exit_code=$code;measurement_count=$measurements.Count;failed_measurements=$failed;missing=$missing;qpa_mismatch=$qpaMismatch;pass=[bool]$valid;log=$log}
  }
}
Remove-Item Env:SPARAMVIEW_CSV_THREE_ROUNDS -ErrorAction SilentlyContinue
# Run the existing real File New/Exit lifecycle with CSV, without deleting
# or replacing the original PNG suite. Its full workspace assertions remain.
$env:QT_QPA_PLATFORM = $Platforms[0]
$env:SPARAMVIEW_EYE_EXPORT_LIFECYCLE_CSV = '1'
$workspaceLog = Join-Path $evidencePath 'workspace-csv.log'
& $workspace (Join-Path $bundlePath 'examples/demo.siproject') (Join-Path $evidencePath 'workspace-csv') '1440' '980' 2>&1 | Tee-Object -FilePath $workspaceLog
$code = $LASTEXITCODE
$workspacePass = $code -eq 0 -and (Select-String -Path $workspaceLog -SimpleMatch '032_16A_CSV_FILE_NEW_EXIT_PASS') -and
  ((Get-FileHash $workspace -Algorithm SHA256).Hash -eq $workspaceSha)
$results += [pscustomobject]@{kind='workspace_csv';architecture=$arch;qpa=$Platforms[0];sha256=$workspaceSha;exit_code=$code;pass=[bool]$workspacePass;log=$workspaceLog}
$results | ConvertTo-Json -Depth 8 | Set-Content -Encoding utf8 (Join-Path $evidencePath 'results.json')
if (@($results | Where-Object { -not $_.pass }).Count -gt 0) { throw '032_16A qualification failed; all rounds retained' }
