# LightBurn Addons

An independent collection of tools that extend LightBurn, with a place for users and contributors to share improvements, report problems, and propose new addons.

> The intention of this repository is to expand LightBurn's capabilities and make it easier to use, with respect for LightBurn and the work of its developers.

This is an unofficial project, maintained independently of LightBurn Software. The current tools appear in **Addons**, after **Help** in LightBurn's menu bar.

## Addons

| Addon | What it does | Status |
| --- | --- | --- |
| [Taper Warp Tools](addons/taper-warp-tools/README.md) | Taper Warp v2 and Dual Taper Warp with integrated 3D studio scenes, PNG and 360° video exports, adjustable deformation, and saved profiles | Integrated 3D studio update user-validated on LightBurn 2.2.01 with addon 0.7.15 |
| [Telegram Notifications](addons/telegram-notifications/README.md) | Sends a Telegram notice when LightBurn reports completion | Implemented; user-validated with LightBurn 2.2.01 in the rotary/split workflow |
| [Swap Positions](addons/swap-positions/README.md) | Exchanges the centers of two vector objects or groups with one Undo | User-validated in LightBurn |
| [Name + Logo](addons/name-logo/README.md) | Editable names with a fixed right edge, CSV/TXT batches, JCZ Live Framing and offline simulation | Flat JCZ batch engraving user-validated on LightBurn 2.2.01 with addon 0.7.1 |
| [Rotary Assistant](addons/rotary-settle/README.md) | Checks selected shapes, inserts a shape-size test pattern, and configures a wait after rotary positioning in whole-shape mode | User-validated on LightBurn 2.2.01 with JCZ Galvo and addon 0.7.23 |

All addons currently use the same launcher and native bridge. Telegram setup is separate from the vector tools. See the [roadmap](ROADMAP.md) for planned work.

Fresh builds include both measurement-driven vessel shapes in the 3D viewer. See the [Taper Warp Tools installation guide](addons/taper-warp-tools/INSTALL.md#3d-preview) for the default geometry and optional local meshes.

## Get started

- **Use the tools:** follow the [installation guide](INSTALL.md).
- **See the 2D preview and placement workflow:** view the [Taper Warp Tools screenshots](addons/taper-warp-tools/README.md#screenshots).
- **Check your LightBurn build:** read [compatibility](docs/COMPATIBILITY.md).
- **Build locally:** install the Visual Studio 2022 x64 C++ tools and Windows SDK, open an **x64 Native Tools Command Prompt for VS**, and run `build.cmd` from the repository root. The launcher, DLL, and `viewer/` assets go to `addons/taper-warp-tools/build/`.

End users do not need REA or a Qt SDK. REA is used for compatibility investigations by maintainers and AI agents. Building the existing source requires neither LightBurn files nor a Qt SDK.

## Help improve the project

You can contribute reproducible bug reports, compatibility checks, documentation, translations, addon ideas, or code. Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. Use the repository's [issue templates](https://github.com/satoshi-lua/lightburn-addons/issues/new/choose) to report a problem or suggest a tool.

The [architecture guide](docs/ARCHITECTURE.md) explains the repository layout. [AGENTS.md](AGENTS.md) contains instructions for AI-assisted work, including compatibility and interactive-testing boundaries.

## Project status and licensing

Current runtime support is Windows x64 and is tied to exact LightBurn executable builds. LightBurn is a separate product and is not distributed here. This project does not bypass licensing, activation, trial limits, or paid features.

An open-source license has not yet been selected for this repository. Public source availability does not by itself grant general reuse or redistribution rights. Licensing is a pending maintainer decision.

## Contact

For project questions or feedback, email [motar2kfan@gmail.com](mailto:motar2kfan@gmail.com). For issues others can reproduce or help resolve, a GitHub issue keeps the discussion available to the community.
