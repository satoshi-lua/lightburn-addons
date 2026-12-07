# Installing LightBurn Addons

Each addon documents its supported builds, setup, settings, and removal steps. Start with [compatibility](docs/COMPATIBILITY.md) before loading any addon.

| Addon | Installation and manual checks |
| --- | --- |
| Taper Warp Tools | [Install Taper Warp Tools](addons/taper-warp-tools/INSTALL.md) |
| Telegram Notifications | [Connect a bot and validate notifications](addons/telegram-notifications/README.md#install-and-connect-your-bot) |
| Swap Positions | [Exchange two selected vectors or groups](addons/swap-positions/README.md#use) |
| Name + Logo | [Position variable names and a following logo](addons/name-logo/README.md) |

For a local source checkout, open an **x64 Native Tools Command Prompt for VS** in the repository root and run:

```bat
build.cmd
```

The Taper Warp launcher and DLL are written together to `addons/taper-warp-tools/build/`. Save your work and close LightBurn before running that launcher yourself. Building and running the standalone tests do not start LightBurn.

REA is not required to install or use the existing tools. It is a maintainer tool for investigating compatibility with new LightBurn builds.

Geometry and position profiles are local settings. Preserve `taper-tools.ini` when changing the folder from which you run Taper Warp Tools; see its installation guide for the update procedure.
