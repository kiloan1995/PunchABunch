# Punch A Bunch

## Checking for compile errors

After changing C++ code, run `npm run build` to compile the editor target (PunchABunchEditor, Win64, Development) and check for errors. It exits non-zero when the build fails.

- Close the editor and any running game first. Otherwise the DLL link step fails.
- To build another configuration or target, pass options after `--`, e.g. `npm run build -- -Config DebugGame`.
