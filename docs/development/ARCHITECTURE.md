# Repository architecture

```text
runtime/
  launcher/              Starts the selected LightBurn build and loads the addon bridge
  installer/             Per-user Windows setup and shortcut creation
  bridge/                Shared Addons menu, editor access, Qt helpers, and preferences
  compatibility/         Executable profiles and image verification
  tests/                 Standalone executable-profile checks
addons/
  taper-warp-tools/      Warp dialogs, geometry, placement, and 3D viewer
  rotary-assistant/      Shape validation, test pattern, and rotary settle delay
  name-logo/             Name and logo layout, previews, and batches
  swap-positions/        Native center-to-center position exchange
  telegram-notifications/ Job completion notifications
docs/
  user/                  Menu illustration
  compatibility/         Supported builds and recorded verification
  development/           Build, architecture, and REA porting guides
.github/                 Build workflow, issue forms, and pull request template
```

## Shared runtime

The launcher verifies the selected LightBurn executable and creates a hash-specific backup. The bridge owns the **Addons** menu and uses an adapter selected by the executable’s exact SHA-256. All tools build into one versioned DLL.

The bridge includes the native adapters in one translation unit. The adapters use the host’s Qt exports and the shared editor helpers. Every addon owns its feature code, standalone tests, and user guide.

## Build and settings

Compile from the root with `build.cmd`. See [build and test commands](BUILD.md) for individual targets. The runtime still ships from `addons/taper-warp-tools/build/` with `TaperWarpTools.exe` as its entry point. Existing shortcuts use that path, and `taper-tools.ini` stays beside the launcher. The warp viewer assets remain with Taper Warp Tools and are copied alongside the build. Telegram keeps its token in Windows Credential Manager.

Setup copies the same runtime to a per-user install directory and points the Start menu shortcut there. Its optional preference import copies an existing `taper-tools.ini` only when the destination has none.

## Add a tool

Keep the tool’s code, tests, and workflow under `addons/<addon-id>/`. Register the native menu action in the shared bridge and add the tool to the root catalog and build checks. Document its required LightBurn build or controller and record static, standalone, and interactive verification separately. Use the [REA porting guide](PORTING_WITH_REA.md) for exact-build native bindings.
