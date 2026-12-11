#!/usr/bin/env bash
# Compiles the C++ code (default: PunchABunchEditor, Mac, Development) with UnrealBuildTool.
# macOS counterpart of build.ps1. Close the editor and any running game first: a loaded
# dylib makes the link step fail.
#
#   npm run build:mac                                  # editor target, Development
#   npm run build:mac -- -Config DebugGame             # pass other options after --
#   npm run build:mac -- -Target PunchABunch -Config Shipping
#   npm run build:mac -- -Engine "/path/to/UE_5.9"     # engine somewhere else
set -euo pipefail

Target="PunchABunchEditor"
Config="Development"
Platform="Mac"
Engine="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.9}"

usage() {
    sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'
    exit "${1:-0}"
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -Target|--target)     Target="${2:?missing value for $1}"; shift 2 ;;
        -Config|--config)     Config="${2:?missing value for $1}"; shift 2 ;;
        -Platform|--platform) Platform="${2:?missing value for $1}"; shift 2 ;;
        -Engine|--engine)     Engine="${2:?missing value for $1}"; shift 2 ;;
        -h|--help)            usage 0 ;;
        *) echo "Unknown option: $1" >&2; usage 1 ;;
    esac
done

case "$Config" in
    Debug|DebugGame|Development|Test|Shipping) ;;
    *) echo "Invalid -Config '$Config' (Debug, DebugGame, Development, Test, Shipping)" >&2; exit 1 ;;
esac

ScriptDir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
Project="$(cd "$ScriptDir/../.." && pwd)/PunchABunch.uproject"
BuildSh="$Engine/Engine/Build/BatchFiles/Mac/Build.sh"

if [[ ! -x "$BuildSh" ]]; then
    echo "Build.sh not found at '$BuildSh'. Pass -Engine or set UE_ENGINE_DIR." >&2
    exit 1
fi

if [[ "$Target" == *Editor ]]; then
    running="$(pgrep -l -x 'UnrealEditor|PunchABunch.*' 2>/dev/null | awk '{print $2}' | sort -u | paste -sd ',' - || true)"
    if [[ -n "$running" ]]; then
        echo "WARNING: Unreal is running ($running): close it first, or the dylib link will fail." >&2
    fi
fi

exec "$BuildSh" "$Target" "$Platform" "$Config" "-Project=$Project" -WaitMutex
