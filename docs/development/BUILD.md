# Build and test on Windows

Install the Visual Studio 2022 x64 C++ tools and Windows SDK. Open an **x64 Native Tools Command Prompt for VS** at the repository root.

```bat
build.cmd
```

The build compiles the launcher and bridge and runs the standalone checks. It uses the Windows SDK and MSVC, with no Qt SDK or LightBurn files required. Use the [REA porting guide](PORTING_WITH_REA.md) when investigating a new LightBurn build.

| Command | Scope |
| --- | --- |
| `build.cmd` | Integrated runtime and all standalone checks |
| `build.cmd runtime` | Launcher, bridge, viewer assets, and executable-profile checks |
| `build.cmd taper-warp-tools` | Same integrated build as the default command |
| `build.cmd rotary-assistant` | Shape-size checks, test-pattern geometry, and rotary settle timing |
| `build.cmd swap-positions` | Swap Positions checks |
| `build.cmd name-logo` | Name + Logo checks |
| `build.cmd telegram-notifications` | Synthetic Telegram tests and the optional Qt observer test executable |

The launcher and bridge still build to `addons/taper-warp-tools/build/`. The legacy `rotary-settle` and `rotary-shape-check` build targets run their respective tests.

The [Windows workflow](../../.github/workflows/windows-build.yml) runs the integrated build and standalone checks in GitHub Actions. Interactive LightBurn validation belongs to the operator and is recorded in the [compatibility guide](../compatibility/README.md).

The maintainer confirmed the reorganized Windows build with addon 0.7.23.

The [panel illustrations](panel-previews.html) use sample values. Open the HTML file locally and choose a panel from its navigation to check or update an illustration without launching LightBurn.

## Build the installer

After running `build.cmd`, install [Inno Setup](https://jrsoftware.org/inno-setup/downloads) 6.3 or newer. In PowerShell at the repository root, run:

```powershell
.\runtime\installer\build-installer.ps1
```

The installer is written to `dist/LightBurnAddonsSetup.exe`. Use `-CompilerPath` to point to a portable copy of `ISCC.exe`. The installer includes the built launcher, matching bridge, standard viewer assets, and MIT license. It excludes local preferences, credentials, backups, and optional meshes.

`package.cmd` is a separate, opt-in packaging command for portable distribution. Its output remains in `addons/taper-warp-tools/dist/`.
