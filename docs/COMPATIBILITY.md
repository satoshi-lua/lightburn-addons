# Compatibility

Current addons target Windows x64. Support is tied to an exact LightBurn executable SHA-256, not only the displayed version number. A different executable requires investigation before its adapter is enabled.

| LightBurn | Executable SHA-256 | Taper Warp Tools evidence |
| --- | --- | --- |
| 2.1.04 | `68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b` | Existing adapter preserved; standalone profile checks |
| 2.2.01 | `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b` | [Static adapter review](lightburn-2.2.01.md) and standalone tests |

The user has reported successful warp and placement workflows during development. These reports do not establish coverage of every project, controller, or subsequent UI change. The Addons menu change and future notifications require their own manual checks.

## Check a local executable

```powershell
Get-FileHash -LiteralPath 'C:\Program Files\LightBurn\LightBurn.exe' -Algorithm SHA256
```

Compare the complete hash. The launcher rejects unknown builds and checks the mapped image before using native interfaces. Do not disable these checks to force compatibility.

## Investigate an update

Maintainers and AI agents should follow [PORTING_WITH_REA.md](PORTING_WITH_REA.md) and the repository's [AGENTS.md](../AGENTS.md). REA is an investigation tool, not an end-user requirement.

Record static findings, standalone checks, and manual results separately. The [Taper Warp Tools manual checks](../addons/taper-warp-tools/INSTALL.md#test-both-tools) describe what the user verifies in LightBurn.

Telegram Notifications 0.4.1 is an implementation candidate for the exact 2.2.01 hash above. Protocol/service tests and a separate-process Qt 6.11.2 observer check passed. Automatic observation stays disabled on 2.1.04. Galvo completion, cancellation, framing, and rotary behavior require the [manual notification checks](../addons/telegram-notifications/README.md#manual-checks). This does not establish support for other controllers or fault paths.
