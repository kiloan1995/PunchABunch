# Punch A Bunch

## Checking for compile errors

After changing C++ code, run `npm run build` to compile the editor target (PunchABunchEditor, Win64, Development) and check for errors. It exits non-zero when the build fails.

- Close the editor and any running game first. Otherwise the DLL link step fails.
- To build another configuration or target, pass options after `--`, e.g. `npm run build -- -Config DebugGame`.
- On macOS, use `npm run build:mac` instead (PunchABunchEditor, Mac, Development; same options). It expects the engine at `/Users/Shared/Epic Games/UE_5.9`; override with `-Engine <path>` or `UE_ENGINE_DIR`. `npm run run:mac` opens the editor (`-- -Game` starts the game instead).
