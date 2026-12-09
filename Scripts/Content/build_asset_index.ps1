<#
Writes Saved/AssetIndex/index.jsonl + packs.txt: every static mesh in /Game with size, triangles, nanite, collision.
Headless (no window, no rendering). If the editor is open, run build_asset_index.py there instead
(Tools > Execute Python Script, or via the Unreal MCP server) - this script does not need it closed, but it is faster.

  powershell -ExecutionPolicy Bypass -File Scripts\Content\build_asset_index.ps1 [-Root /Game/SomePack]
#>
param(
    [string]$Root = "/Game",
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.9"
)
$ErrorActionPreference = "Stop"
$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\PunchABunch.uproject")

# -script= cannot take a path with spaces: run a temp copy.
$Py = Join-Path $env:TEMP "pab_build_asset_index.py"
Copy-Item (Join-Path $PSScriptRoot "build_asset_index.py") $Py -Force
$env:PAB_INDEX_ROOT = $Root

& (Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe") "$Project" -run=pythonscript "-script=$($Py -replace '\\', '/')" -unattended -nosplash -nullrhi -stdout |
    Select-String "PABINDEX" | ForEach-Object { ($_ -split "PABINDEX ")[1] } | Select-Object -Unique
