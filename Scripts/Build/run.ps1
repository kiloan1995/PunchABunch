<#
Opens the project in the Unreal Editor (detached, so the terminal is free again right away).

  npm run run                                    # open the editor
  npm run run -- -Game                           # start the game in a window instead
  npm run run -- -Game -Map /Game/PAB/Maps/L_Lobby?listen
#>
param(
    [switch]$Game,
    [string]$Map = "",
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.9"
)
$ErrorActionPreference = "Stop"
$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\PunchABunch.uproject")
$Editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"

$argList = @("`"$Project`"")
if ($Map) { $argList += $Map }
if ($Game) { $argList += "-game", "-windowed", "-ResX=1280", "-ResY=720" }

Start-Process -FilePath $Editor -ArgumentList $argList
