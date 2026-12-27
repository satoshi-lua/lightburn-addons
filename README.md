# LightBurn Addons

An independent collection of tools for LightBurn on Windows x64. A single launcher adds the tools to LightBurn’s **Addons** menu for vessel engraving, batch personalization, artwork placement, and job notifications.

**[Install LightBurn Addons](INSTALL.md)** · **[Check compatibility](docs/compatibility/README.md)** · **[Contribute](CONTRIBUTING.md)**

![Illustration of the Addons menu with the tools in this collection](docs/user/addons-menu.png)

*Menu illustration based on the current addon labels.*

## Addons

| Tool | Use it to |
| --- | --- |
| [Taper Warp Tools](addons/taper-warp-tools/README.md) | Compensate tapered engraving, save placement profiles, and export 3D customer previews. Includes Taper Warp v2 and Dual Taper Warp. |
| [Rotary Assistant](addons/rotary-assistant/README.md) | Check selected shapes, insert a size test, and set a delay after rotary positioning. |
| [Name + Logo](addons/name-logo/README.md) | Engrave variable names and a logo with a fixed right edge, using a CSV or TXT batch. |
| [Swap Positions](addons/swap-positions/README.md) | Exchange the centers of two objects or groups in one undo step. |
| [Telegram Notifications](addons/telegram-notifications/README.md) | Receive a Telegram message when LightBurn reports that a job finished. |

Support depends on the exact LightBurn build and, for some tools, the controller. [See the per-tool compatibility details](docs/compatibility/README.md).

## Contribute

Report a reproducible issue, share a compatibility result, improve a guide, or propose an addon. Use the [issue templates](https://github.com/satoshi-lua/lightburn-addons/issues/new/choose) or read [CONTRIBUTING.md](CONTRIBUTING.md) for local development.

[Architecture](docs/development/ARCHITECTURE.md) · [Build and tests](docs/development/BUILD.md) · [REA porting guide](docs/development/PORTING_WITH_REA.md) · [Agent instructions](AGENTS.md)

## Project status

The intention of this independent project is to expand LightBurn’s capabilities and make it easier to use, with respect for LightBurn and its developers. LightBurn is a separate product. The project keeps licensing and activation checks intact.

## License

LightBurn Addons is available under the [MIT License](LICENSE). LightBurn and any separately licensed third-party components remain under their respective terms.
