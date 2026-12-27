# Install LightBurn Addons

The tools share one launcher on Windows x64. Check your LightBurn build and controller in the [compatibility guide](docs/compatibility/README.md).

## Install with Setup

1. Get **LightBurnAddonsSetup.exe** from [Releases](https://github.com/satoshi-lua/lightburn-addons/releases) when available. If you are working from a source checkout, see [Build the installer](docs/development/BUILD.md#build-the-installer).
2. Save your project and close LightBurn. Run Setup and confirm the detected LightBurn path, or browse to `LightBurn.exe` if it is installed elsewhere.
3. If you already use a portable copy, you can select the `taper-tools.ini` next to its launcher to import its profiles and preferences during your first installation.
4. Open **LightBurn + Addons** from the Start menu. Choose a tool under **Addons**, after **Help**. The [addon catalog](README.md#addons) links to each tool's workflow.

Setup installs for the current Windows user under `%LOCALAPPDATA%\Programs\LightBurn Addons`. The existing LightBurn shortcut still opens LightBurn normally. If a LightBurn update has no matching compatibility profile, **LightBurn + Addons** offers to open it in its normal mode.

## Build from source or use a portable copy

1. From an **x64 Native Tools Command Prompt for VS**, run `build.cmd` at the repository root. See [Build and tests](docs/development/BUILD.md) for prerequisites. The launcher, versioned bridge DLL, and `viewer/` assets go to `addons/taper-warp-tools/build/`.
2. Save your project, close LightBurn, and run `TaperWarpTools.exe` from that folder. If the launcher cannot find LightBurn in the default location, it opens a file picker. It creates a local, hash-specific backup of the executable in the launcher folder before loading the addons.
3. Once LightBurn opens, choose a tool under **Addons**, after **Help**.

For an existing portable copy, keep the launcher, bridge DLL, and `viewer/` together in a writable folder. To choose a particular LightBurn installation, pass its full executable path to the launcher.

```bat
TaperWarpTools.exe "D:\Apps\LightBurn\LightBurn.exe"
```

## Update and keep your profiles

Close LightBurn and run the new Setup over the existing installation. Setup keeps `taper-tools.ini` in place, and [Telegram settings](addons/telegram-notifications/README.md) stay in Windows Credential Manager. Run Setup again to point the shortcut to a different LightBurn installation.

For a portable copy, keep `taper-tools.ini` beside your launcher. If you move to a new folder, close LightBurn and copy the existing INI to the new location.

## Troubleshooting and removal

For startup problems, check `launcher-error.log` and `bridge.log` beside the launcher. Include the exact LightBurn version and executable hash in a report and remove any private information.

Remove the installed copy from **Settings → Apps → Installed apps → LightBurn Addons**. The uninstaller leaves your local preferences available for a later reinstall. To remove a portable copy, close LightBurn, save any local settings or backups you want, and remove the launcher folder.
