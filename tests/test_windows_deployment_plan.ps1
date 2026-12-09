# Test the real routing helper and script structure without running a build.
$ErrorActionPreference = 'Stop'
$path = Join-Path (Split-Path -Parent $PSScriptRoot) 'scripts/build_windows.ps1'
$tokens = $null
$errors = $null
$ast = [System.Management.Automation.Language.Parser]::ParseFile($path,[ref]$tokens,[ref]$errors)
if ($errors.Count -ne 0) { throw "Build script parse errors: $errors" }
$helpers = @($ast.FindAll({
  param($node)
  $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and
    $node.Name -eq 'Get-SParamDeploymentPlan'
},$true))
if ($helpers.Count -ne 1) { throw 'Exactly one deployment routing helper required' }
. ([scriptblock]::Create($helpers[0].Extent.Text))
$cases = @(
  @{target='x64'; hostOS='X64'; has=$true; cross=$false; crt='x64'; vs='Microsoft.VisualStudio.Component.VC.Tools.x86.x64'},
  @{target='x64'; hostOS='Arm64'; has=$true; cross=$false; crt='x64'; vs='Microsoft.VisualStudio.Component.VC.Tools.x86.x64'},
  @{target='ARM64'; hostOS='X64'; has=$true; cross=$true; crt='arm64'; vs='Microsoft.VisualStudio.Component.VC.Tools.ARM64'},
  @{target='ARM64'; hostOS='X64'; has=$false; cross=$true; crt='arm64'; vs='Microsoft.VisualStudio.Component.VC.Tools.ARM64'},
  @{target='ARM64'; hostOS='Arm64'; has=$true; cross=$false; crt='arm64'; vs='Microsoft.VisualStudio.Component.VC.Tools.ARM64'},
  @{target='ARM64'; hostOS='Arm64'; has=$false; cross=$true; crt='arm64'; vs='Microsoft.VisualStudio.Component.VC.Tools.ARM64'}
)
foreach ($case in $cases) {
  $plan = Get-SParamDeploymentPlan -Target $case.target -HostOS $case.hostOS -HasTargetDeploy $case.has
  if ($plan.UseHostDeploy -ne $case.cross -or $plan.CrtArch -cne $case.crt -or $plan.VsComponent -cne $case.vs) {
    throw "Wrong deployment plan for $($case | ConvertTo-Json -Compress)"
  }
}
$text = Get-Content -LiteralPath $path -Raw
foreach ($fragment in @(
    "Invoke-Checked 'ctest' @(",
    "Invoke-Checked 'cmake' @('--install'",
    'Write-Host "Ready:',
    'Write-Host "Validation metadata:',
    'if ($versionInfo.ProductName',
    'deploy_arm64_crt.py'
)) {
  if ([regex]::Matches($text,[regex]::Escape($fragment)).Count -ne 1) {
    throw "Missing or repeated deployment phase: $fragment"
  }
}
if ($text.Contains("'x64/Microsoft.VC143.CRT'")) { throw 'Hardcoded x64 CRT path' }
Write-Host 'PASS: 6 deployment plans, PowerShell parse, single install/test/metadata phases'
