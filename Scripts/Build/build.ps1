<#
Compiles the C++ code (default: PunchABunchEditor, Win64, Development) with UnrealBuildTool.
Close the editor and any running game first: a loaded DLL makes the link step fail.

  npm run build                                  # editor target, Development
  npm run build -- -Config DebugGame             # pass other options after --
  npm run build -- -Target PunchABunch -Config Shipping
#>
param(
    [string]$Target = "PunchABunchEditor",
    [ValidateSet("Debug", "DebugGame", "Development", "Test", "Shipping")]
    [string]$Config = "Development",
    [string]$Platform = "Win64",
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.9"
)
$ErrorActionPreference = "Stop"
$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\PunchABunch.uproject")

$running = Get-Process UnrealEditor*, PunchABunch* -ErrorAction SilentlyContinue
if ($running -and $Target -like "*Editor") {
    Write-Warning "Unreal is running ($($running.Name -join ', ')): close it first, or the DLL link will fail."
}

& (Join-Path $Engine "Engine\Build\BatchFiles\Build.bat") $Target $Platform $Config "-Project=$Project" -WaitMutex
exit $LASTEXITCODE
