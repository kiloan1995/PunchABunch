#!/usr/bin/env bash
# Opens the project in the Unreal Editor (detached, so the terminal is free again right away).
# macOS counterpart of run.ps1.
#
#   npm run run:mac                                    # open the editor
#   npm run run:mac -- -Game                           # start the game in a window instead
#   npm run run:mac -- -Game -Map "/Game/PAB/Maps/L_Lobby?listen"
#   npm run run:mac -- -Engine "/path/to/UE_5.9"       # engine somewhere else
set -euo pipefail

Game=0
Map=""
Engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9}"

usage() {
    sed -n '2,8p' "$0" | sed 's/^# \{0,1\}//'
    exit "${1:-0}"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -Game|--game)     Game=1; shift ;;
        -Map|--map)       Map="${2:?missing value for $1}"; shift 2 ;;
        -Engine|--engine) Engine="${2:?missing value for $1}"; shift 2 ;;
        -h|--help)        usage 0 ;;
        *) echo "Unknown option: $1" >&2; usage 1 ;;
    esac
done

ScriptDir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
Project="$(cd "$ScriptDir/../.." && pwd)/PunchABunch.uproject"
EditorApp="$Engine/Engine/Binaries/Mac/UnrealEditor.app"

if [[ ! -d "$EditorApp" ]]; then
    echo "UnrealEditor.app not found at '$EditorApp'. Pass -Engine or set UE_ENGINE_DIR." >&2
    exit 1
fi

args=("$Project")
[[ -n "$Map" ]] && args+=("$Map")
(( Game )) && args+=(-game -windowed -ResX=1280 -ResY=720)

# -n: always start a new instance, so the editor and a -Game window can run side by side.
open -n "$EditorApp" --args "${args[@]}"
