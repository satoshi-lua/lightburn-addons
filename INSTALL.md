# Install LightBurn Addons

The tools share one launcher on Windows x64. Check your version and controller in the [compatibility guide](docs/compatibility/README.md).

1. From an **x64 Native Tools Command Prompt for VS**, run `build.cmd` at the repository root. See [Build and tests](docs/development/BUILD.md) for prerequisites. The launcher, versioned bridge DLL, and `viewer/` assets go to `addons/taper-warp-tools/build/`.
2. Save your project, close LightBurn, and run `TaperWarpTools.exe` from that folder. If the launcher cannot find LightBurn in the default location, it opens a file picker. It creates a local, hash-specific backup of the executable in the launcher folder before loading the addons.
3. Once LightBurn opens, choose a tool under **Addons**, after **Help**. The [addon catalog](README.md#addons) links to the workflow for each tool.

For an existing portable copy, keep the launcher, bridge DLL, and `viewer/` together in a writable folder. To choose a particular LightBurn installation, pass its full executable path to the launcher.

```bat
TaperWarpTools.exe "D:\Apps\LightBurn\LightBurn.exe"
```

## Update and keep your profiles

Keep `taper-tools.ini` beside your launcher. If you move to a new folder, close LightBurn and copy the existing INI to the new location. It stores geometry and placement profiles, preview preferences, and settings for tools such as Rotary Assistant. Telegram uses [Windows Credential Manager](addons/telegram-notifications/README.md).

## Troubleshooting and removal

For startup problems, check `launcher-error.log` and `bridge.log` beside the launcher. Include the exact LightBurn version and executable hash in a report and remove any private information.

To use LightBurn on its own, reopen it from its usual shortcut. To remove the addons, close LightBurn and save any local settings or backups you want before removing the launcher folder.
