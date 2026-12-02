param(
  [string]$QtRoot = $env:QT_ROOT_DIR,
  [ValidateSet('MSVC','MinGW')][string]$Compiler = 'MSVC',
  [ValidateSet('x64','ARM64')][string]$Architecture = 'x64',
  [string]$HostQtRoot = $env:QT_HOST_PATH,
  [switch]$SkipTests,
  [switch]$SkipDeploy,
  [switch]$SkipPreflight,
  [switch]$NativeNinja
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$cmakeProject = Get-Content (Join-Path $projectRoot 'CMakeLists.txt') -Raw
$coreHeader = Get-Content (Join-Path $projectRoot 'include/si/core.hpp') -Raw
if ($cmakeProject -notmatch 'project\(SParamView VERSION ([0-9]+\.[0-9]+\.[0-9]+)') {
  throw 'Unable to determine the numeric release version from CMakeLists.txt.'
}
$numericVersion = $Matches[1]
if ($coreHeader -notmatch 'inline constexpr const char \*version = "([0-9]+\.[0-9]+\.[0-9]+[a-z]?)"') {
  throw 'Unable to determine the release label from core.hpp.'
}
$releaseVersion = $Matches[1]
if ($releaseVersion -ne $numericVersion -and $releaseVersion -ne ($numericVersion + 'a')) {
  throw "CMake numeric version and the public release label disagree: $numericVersion / $releaseVersion"
}

if (-not $QtRoot -or -not (Test-Path $QtRoot)) {
  throw 'Set -QtRoot to the Qt target kit. x64: msvc2022_64 or mingw_64; ARM64: msvc2022_arm64.'
}
if ($Architecture -eq 'ARM64' -and $Compiler -ne 'MSVC') {
  throw 'Windows ARM64 is supported with MSVC 2022 only. MinGW ARM64 is not supported by the Qt 6.8 Windows target used by SParamView.'
}

function Invoke-Checked {
  param([string]$Program, [string[]]$Arguments)
  & $Program @Arguments
  if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}

function Get-FileSha256([string]$Path) {
  return (Get-FileHash -Algorithm SHA256 -Path $Path).Hash.ToLowerInvariant()
}

# Pure routing helper: tested without installing Qt or invoking a build.
function Get-SParamDeploymentPlan {
  param([ValidateSet('x64','ARM64')][string]$Target,
        [string]$HostOS, [bool]$HasTargetDeploy)
  $arm = $Target -eq 'ARM64'
  [pscustomobject]@{
    UseHostDeploy = $arm -and ($HostOS -ne 'Arm64' -or -not $HasTargetDeploy)
    CrtArch = if ($arm) { 'arm64' } else { 'x64' }
    VsComponent = if ($arm) { 'Microsoft.VisualStudio.Component.VC.Tools.ARM64' } else { 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64' }
  }
}

$archTag = if ($Architecture -eq 'ARM64') { 'ARM64' } else { 'x64' }
$buildRoot = Join-Path $projectRoot ("build-windows-" + $archTag.ToLowerInvariant())
$deployRoot = Join-Path $projectRoot ("dist\SParamView-Windows-" + $archTag)
$validationRoot = Join-Path $projectRoot ("validation-windows-" + $archTag.ToLowerInvariant())
New-Item -ItemType Directory -Path $validationRoot -Force | Out-Null

if ($Architecture -eq 'ARM64' -and -not $SkipPreflight) {
  $preflight = Join-Path $PSScriptRoot 'preflight_windows_arm64.ps1'
  $report = Join-Path $validationRoot 'preflight.json'
  $preflightArgs = @('-NoProfile','-ExecutionPolicy','Bypass','-File',$preflight,'-QtRoot',$QtRoot,'-Report',$report)
  if ($HostQtRoot) { $preflightArgs += @('-HostQtRoot',$HostQtRoot) }
  if ($NativeNinja) { $preflightArgs += @('-ExpectedQtVersion','6.8.5') }
  Invoke-Checked 'powershell.exe' $preflightArgs
}

$cmakeArgs = @('-S',$projectRoot,'-B',$buildRoot,"-DCMAKE_PREFIX_PATH=$QtRoot")
if ($NativeNinja) {
  $nativeArch = if ($Architecture -eq 'ARM64') { 'arm64' } else { 'x64' }
  $actualOS = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
  if ($Compiler -ne 'MSVC' -or $actualOS -ne $Architecture -or
      $env:VSCMD_ARG_HOST_ARCH -ne $nativeArch -or $env:VSCMD_ARG_TGT_ARCH -ne $nativeArch -or $HostQtRoot) {
    throw 'Patched Qt route requires native MSVC and native target SDK'
  }
  $cmakeArgs += @('-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_C_COMPILER=cl','-DCMAKE_CXX_COMPILER=cl','-DCMAKE_OBJECT_PATH_MAX=220')
} elseif ($Compiler -eq 'MSVC') {
  $cmakeArgs += @('-G','Visual Studio 17 2022','-A',$Architecture)
} else {
  $cmakeArgs += @('-G','Ninja','-DCMAKE_BUILD_TYPE=Release')
}

# A target ARM64 Qt package can use x64 host tools while cross-compiling.
if ($Architecture -eq 'ARM64' -and $HostQtRoot) {
  if (-not (Test-Path $HostQtRoot)) { throw "Host Qt path does not exist: $HostQtRoot" }
  $cmakeArgs += "-DQT_HOST_PATH=$HostQtRoot"
}

Invoke-Checked 'cmake' $cmakeArgs
Invoke-Checked 'cmake' @('--build',$buildRoot,'--config','Release','--parallel','4')

# Fail early if the produced executable architecture is not the requested one.
$python = Get-Command python -ErrorAction SilentlyContinue
if (-not $python) { throw 'python is required for release architecture verification.' }
$appCandidate = Join-Path $buildRoot 'Release\SParamView.exe'
if (-not (Test-Path $appCandidate)) { $appCandidate = Join-Path $buildRoot 'SParamView.exe' }
if (-not (Test-Path $appCandidate)) { throw "SParamView.exe not found under $buildRoot" }
$versionInfo = (Get-Item $appCandidate).VersionInfo
# Windows fixed-file metadata is numeric (e.g. 1.2.5.0); StringFileInfo uses the public release label.
$revision = if ($releaseVersion -match 'a$') { '1' } else { '0' }
$versionRegex = '^(?:' + [regex]::Escape($releaseVersion) + '|' + [regex]::Escape("$numericVersion.$revision") + ')$'
if ($versionInfo.ProductName -ne 'SParamView') { throw "EXE ProductName mismatch: $($versionInfo.ProductName)" }
if ($versionInfo.ProductVersion -notmatch $versionRegex) { throw "EXE ProductVersion mismatch: $($versionInfo.ProductVersion) expected $releaseVersion" }
if ($versionInfo.FileVersion -notmatch $versionRegex) { throw "EXE FileVersion mismatch: $($versionInfo.FileVersion) expected $releaseVersion" }
if ($versionInfo.LegalCopyright -ne 'Copyright © 2026 july') { throw "EXE LegalCopyright mismatch: $($versionInfo.LegalCopyright)" }
$exeMetadata = [ordered]@{
  product_name = $versionInfo.ProductName
  product_version = $versionInfo.ProductVersion
  file_version = $versionInfo.FileVersion
  legal_copyright = $versionInfo.LegalCopyright
}
$exeMetadata | ConvertTo-Json | Set-Content -Path (Join-Path $validationRoot 'exe_metadata.json') -Encoding UTF8
Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'verify_pe_machine.py'),$appCandidate,$Architecture,(Join-Path $validationRoot 'build_architecture.json'))

$osArch = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
$canRunTarget = ($Architecture -eq 'x64' -and $osArch -in @('X64','Arm64')) -or ($Architecture -eq 'ARM64' -and $osArch -eq 'Arm64')
if (-not $SkipTests) {
  if ($canRunTarget) {
    $env:PATH = (Join-Path $QtRoot 'bin') + [IO.Path]::PathSeparator + $env:PATH
    $env:QT_PLUGIN_PATH = Join-Path $QtRoot 'plugins'
    Invoke-Checked 'ctest' @('--test-dir',$buildRoot,'-C','Release','--output-on-failure')
  } else {
    Write-Warning "Skipping target runtime tests: OS=$osArch target=$Architecture. Native Windows $Architecture execution is mandatory before release."
  }
}

if (Test-Path $deployRoot) { Remove-Item $deployRoot -Recurse -Force }
Invoke-Checked 'cmake' @('--install',$buildRoot,'--config','Release','--prefix',$deployRoot)

$deployQt = Join-Path $QtRoot 'bin\windeployqt.exe'
$deploymentPlan = Get-SParamDeploymentPlan -Target $Architecture -HostOS $osArch -HasTargetDeploy (Test-Path $deployQt)
if (-not $SkipDeploy -and $deploymentPlan.UseHostDeploy) {
  if (-not $HostQtRoot) { throw 'ARM64 host-tool deployment requires -HostQtRoot.' }
  & (Join-Path $PSScriptRoot 'deploy_windows_arm64_cross.ps1') -QtRoot $QtRoot -HostQtRoot $HostQtRoot -BundleRoot $deployRoot
} elseif (-not $SkipDeploy) {
  if (Test-Path $deployQt) {
    # windeployqt needs the actual Visual Studio VC directory to collect
    # deployable MSVC runtime components. Do not silence its warning.
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (-not (Test-Path $vswhere)) { throw 'vswhere.exe missing: cannot audit MSVC runtime deployment' }
    $vsRoot = & $vswhere -latest -products '*' -requires $deploymentPlan.VsComponent -property installationPath
    if ($LASTEXITCODE -ne 0 -or -not $vsRoot) { throw 'Visual Studio C++ tools not found for windeployqt' }
    $vcDirectory = Join-Path ($vsRoot | Select-Object -First 1) 'VC'
    if (-not (Test-Path (Join-Path $vcDirectory 'Redist/MSVC'))) {
      throw 'Installed Visual Studio is missing MSVC redistributables'
    }
    # Deploy target-native CRT DLLs, never the redistributable installer.
    $redistRoot = Join-Path $vcDirectory 'Redist/MSVC'
    $crtRelative = $deploymentPlan.CrtArch + '/Microsoft.VC143.CRT'
    $runtimeCandidates = @(Get-ChildItem -LiteralPath $redistRoot -Directory |
      Where-Object {
        $parsed = $null
        [version]::TryParse($_.Name, [ref]$parsed)
      } |
      Sort-Object { [version]$_.Name } -Descending |
      ForEach-Object { Join-Path $_.FullName $crtRelative })
    $runtimeCandidates += Join-Path $redistRoot ('v143/' + $crtRelative)
    $runtimeDir = $runtimeCandidates |
      Where-Object { Test-Path -LiteralPath $_ -PathType Container } |
      Select-Object -First 1
    if ($NativeNinja) {
      if (-not $env:VCToolsRedistDir -or -not (Test-Path $env:VCToolsRedistDir)) {
        throw 'Selected MSVC toolset redistributable directory missing'
      }
      $toolsetCrt = @(Get-ChildItem -LiteralPath (Join-Path $env:VCToolsRedistDir $deploymentPlan.CrtArch) -Directory |
        Where-Object { $_.Name -match '^Microsoft\.VC\d+\.CRT
    foreach ($crt in @('msvcp140.dll','vcruntime140.dll')) {
      if (-not (Test-Path (Join-Path $runtimeDir $crt))) {
        throw "Missing required native $Architecture CRT: $crt"
      }
    }
    try {
      $deployArgs = @('--release','--no-translations','--no-system-dxc-compiler','--no-compiler-runtime')
      if ($Architecture -eq 'ARM64') { $deployArgs += '--no-opengl-sw' }
      $deployArgs += (Join-Path $deployRoot 'SParamView.exe')
      Invoke-Checked $deployQt $deployArgs
      # ARM64 SDK CRT folders can contain an x64 vcruntime140_1.dll.
      # Reuse the same native selection/dependency check as cross deployment.
      if ($Architecture -eq 'ARM64') {
        Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'deploy_arm64_crt.py'),$runtimeDir,'--bundle',$deployRoot)
      } else {
        Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'verify_pe_machine.py'),$runtimeDir,$Architecture,(Join-Path $validationRoot 'source_crt_architecture.json'))
        Get-ChildItem -LiteralPath $runtimeDir -Filter '*.dll' -File | Copy-Item -Destination $deployRoot -Force
      }
      $offscreen = Join-Path $QtRoot 'plugins\platforms\qoffscreen.dll'
      if (Test-Path $offscreen) {
        New-Item -ItemType Directory -Path (Join-Path $deployRoot 'platforms') -Force | Out-Null
        Copy-Item $offscreen (Join-Path $deployRoot 'platforms') -Force
      }
    } catch {
      if ($Architecture -eq 'ARM64' -and $osArch -ne 'Arm64') {
        throw 'ARM64 build succeeded, but windeployqt could not run on this x64 host. Re-run with -SkipDeploy and perform deployment on a native Windows ARM64 machine, or use compatible Qt host deployment tooling.'
      }
      throw
    }
  } else {
    throw "windeployqt.exe not found under target Qt: $QtRoot"
  }
}

Copy-Item (Join-Path $projectRoot 'README_KO.md') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'README_FIRST.txt') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'Run_Windows_Verification.cmd') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'LICENSE') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'COPYRIGHT.txt') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'third_party') $deployRoot -Recurse -Force

# Only the GUI launcher belongs at the top level. Qt/MSVC DLLs stay here.
$topLevelExe = @(Get-ChildItem -LiteralPath $deployRoot -File -Filter '*.exe')
if ($topLevelExe.Count -ne 1 -or $topLevelExe[0].Name -ne 'SParamView.exe') {
  throw 'Only SParamView.exe may be installed at the package root'
}
if (-not (Test-Path (Join-Path $deployRoot 'tools\si_cli.exe')) -or
    -not (Test-Path (Join-Path $deployRoot 'tests\si_v130_touchstone_tests.exe'))) {
  throw 'Relocated CLI or tests missing from Windows package'
}

# Every bundled EXE/DLL must match the release architecture. This catches an
# accidental x64 Qt DLL in an ARM64 bundle before native testing.
Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'verify_pe_machine.py'),$deployRoot,$Architecture,(Join-Path $validationRoot 'bundle_architecture.json'))

$binaryFiles = Get-ChildItem -Path $deployRoot -Recurse -File | Where-Object { $_.Extension -in @('.exe','.dll') }
$manifest = [ordered]@{
  application = 'SParamView'
  version = $releaseVersion
  architecture = $Architecture
  compiler = $Compiler
  os_architecture = $osArch
  qt_root = (Resolve-Path $QtRoot).Path
  qt_host_root = if ($HostQtRoot) { (Resolve-Path $HostQtRoot).Path } else { $null }
  generated_utc = [DateTime]::UtcNow.ToString('o')
  binaries = @($binaryFiles | ForEach-Object {
    [ordered]@{ path = $_.FullName.Substring($deployRoot.Length).TrimStart([char]'\'); bytes = $_.Length; sha256 = Get-FileSha256 $_.FullName }
  })
}
$manifest | ConvertTo-Json -Depth 6 | Set-Content -Path (Join-Path $validationRoot 'build_manifest.json') -Encoding UTF8
# Execute the actual deployed bundle as well as the build-tree CTest suite.
if ($canRunTarget -and -not $SkipTests) {
  $env:PATH = $deployRoot + [IO.Path]::PathSeparator + $env:PATH
  $env:QT_PLUGIN_PATH = $deployRoot
  $env:QT_QPA_PLATFORM = 'offscreen'
  Invoke-Checked (Join-Path $deployRoot 'SParamView.exe') @('--selftest',(Join-Path $deployRoot 'examples'),(Join-Path $validationRoot 'packaged-selftest'))
}

Write-Host "Ready: $deployRoot\SParamView.exe ($Architecture)"
Write-Host "Validation metadata: $validationRoot"
 })
      if ($toolsetCrt.Count -ne 1) { throw 'Ambiguous or missing selected MSVC CRT directory' }
      $runtimeDir = $toolsetCrt[0].FullName
    }
    if (-not $runtimeDir) { throw "$Architecture Microsoft CRT runtime DLLs missing" }
    foreach ($crt in @('msvcp140.dll','vcruntime140.dll')) {
      if (-not (Test-Path (Join-Path $runtimeDir $crt))) {
        throw "Missing required native $Architecture CRT: $crt"
      }
    }
    try {
      $deployArgs = @('--release','--no-translations','--no-system-dxc-compiler','--no-compiler-runtime')
      if ($Architecture -eq 'ARM64') { $deployArgs += '--no-opengl-sw' }
      $deployArgs += (Join-Path $deployRoot 'SParamView.exe')
      Invoke-Checked $deployQt $deployArgs
      # ARM64 SDK CRT folders can contain an x64 vcruntime140_1.dll.
      # Reuse the same native selection/dependency check as cross deployment.
      if ($Architecture -eq 'ARM64') {
        Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'deploy_arm64_crt.py'),$runtimeDir,'--bundle',$deployRoot)
      } else {
        Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'verify_pe_machine.py'),$runtimeDir,$Architecture,(Join-Path $validationRoot 'source_crt_architecture.json'))
        Get-ChildItem -LiteralPath $runtimeDir -Filter '*.dll' -File | Copy-Item -Destination $deployRoot -Force
      }
      $offscreen = Join-Path $QtRoot 'plugins\platforms\qoffscreen.dll'
      if (Test-Path $offscreen) {
        New-Item -ItemType Directory -Path (Join-Path $deployRoot 'platforms') -Force | Out-Null
        Copy-Item $offscreen (Join-Path $deployRoot 'platforms') -Force
      }
    } catch {
      if ($Architecture -eq 'ARM64' -and $osArch -ne 'Arm64') {
        throw 'ARM64 build succeeded, but windeployqt could not run on this x64 host. Re-run with -SkipDeploy and perform deployment on a native Windows ARM64 machine, or use compatible Qt host deployment tooling.'
      }
      throw
    }
  } else {
    throw "windeployqt.exe not found under target Qt: $QtRoot"
  }
}

Copy-Item (Join-Path $projectRoot 'README_KO.md') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'README_FIRST.txt') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'Run_Windows_Verification.cmd') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'LICENSE') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'COPYRIGHT.txt') $deployRoot -Force
Copy-Item (Join-Path $projectRoot 'third_party') $deployRoot -Recurse -Force

# Only the GUI launcher belongs at the top level. Qt/MSVC DLLs stay here.
$topLevelExe = @(Get-ChildItem -LiteralPath $deployRoot -File -Filter '*.exe')
if ($topLevelExe.Count -ne 1 -or $topLevelExe[0].Name -ne 'SParamView.exe') {
  throw 'Only SParamView.exe may be installed at the package root'
}
if (-not (Test-Path (Join-Path $deployRoot 'tools\si_cli.exe')) -or
    -not (Test-Path (Join-Path $deployRoot 'tests\si_v130_touchstone_tests.exe'))) {
  throw 'Relocated CLI or tests missing from Windows package'
}

# Every bundled EXE/DLL must match the release architecture. This catches an
# accidental x64 Qt DLL in an ARM64 bundle before native testing.
Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'verify_pe_machine.py'),$deployRoot,$Architecture,(Join-Path $validationRoot 'bundle_architecture.json'))

$binaryFiles = Get-ChildItem -Path $deployRoot -Recurse -File | Where-Object { $_.Extension -in @('.exe','.dll') }
$manifest = [ordered]@{
  application = 'SParamView'
  version = $releaseVersion
  architecture = $Architecture
  compiler = $Compiler
  os_architecture = $osArch
  qt_root = (Resolve-Path $QtRoot).Path
  qt_host_root = if ($HostQtRoot) { (Resolve-Path $HostQtRoot).Path } else { $null }
  generated_utc = [DateTime]::UtcNow.ToString('o')
  binaries = @($binaryFiles | ForEach-Object {
    [ordered]@{ path = $_.FullName.Substring($deployRoot.Length).TrimStart([char]'\'); bytes = $_.Length; sha256 = Get-FileSha256 $_.FullName }
  })
}
$manifest | ConvertTo-Json -Depth 6 | Set-Content -Path (Join-Path $validationRoot 'build_manifest.json') -Encoding UTF8
# Execute the actual deployed bundle as well as the build-tree CTest suite.
if ($canRunTarget -and -not $SkipTests) {
  $env:PATH = $deployRoot + [IO.Path]::PathSeparator + $env:PATH
  $env:QT_PLUGIN_PATH = $deployRoot
  $env:QT_QPA_PLATFORM = 'offscreen'
  Invoke-Checked (Join-Path $deployRoot 'SParamView.exe') @('--selftest',(Join-Path $deployRoot 'examples'),(Join-Path $validationRoot 'packaged-selftest'))
}

Write-Host "Ready: $deployRoot\SParamView.exe ($Architecture)"
Write-Host "Validation metadata: $validationRoot"
