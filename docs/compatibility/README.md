# Compatibility

Current addons target Windows x64. Support is tied to an exact LightBurn executable SHA-256, not only the displayed version number. A different executable requires investigation before its adapter is enabled.

| LightBurn | Executable SHA-256 | Taper Warp Tools evidence |
| --- | --- | --- |
| 2.1.04 | `68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b` | Existing adapter preserved; standalone profile checks |
| 2.2.00 | `ad094c3c6ab5c0a315e0dd1eb6b587619b87e037de11b1385c1248411f71ce89` | Candidate in 0.7.29 for Taper Warp Tools and Swap Positions. Static checks passed. Editor validation is pending. See the [comparison and retest guide](lightburn-2.2.00-2.2.02.md). |
| 2.2.01 | `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b` | Integrated 3D studio update user-validated with addon 0.7.15. See the [adapter review and test results](lightburn-2.2.01.md#verification-status). |
| 2.2.02 | `bf22bcfdc4f5a46b64345e25c347eb88d75c6e900a0c334083c0441e2b67a443` | Candidate in 0.7.28 for Taper Warp Tools and Swap Positions. Static checks passed. Editor validation is pending. See the [comparison and retest guide](lightburn-2.2.00-2.2.02.md). |

## Check a local executable

Swap Positions uses the move constructor for each profiled build. The 2.2.00 and 2.2.02 candidates have static evidence and still need an editor check. See the [interface review](swap-positions.md) for the scope of the original static checks, standalone tests, and manual validation.

Name + Logo uses a text adapter for the exact **2.2.01** hash. The user validated flat JCZ batch engraving with addon 0.7.1. Batch progression and observer behavior have standalone checks. See [native findings](name-logo.md) and [manual checks](../../addons/name-logo/README.md#manual-validation).

Rotary Assistant is restricted to the exact **2.2.01** hash and JCZ Galvo. See the static bindings for [rotary settling](lightburn-2.2.01.md#rotary-settle-delay) and [shape validation](lightburn-2.2.01.md#rotary-shape-check), and the [operator checks](../../addons/rotary-assistant/README.md#verification).

```powershell
Get-FileHash -LiteralPath 'C:\Program Files\LightBurn\LightBurn.exe' -Algorithm SHA256
```

Compare the complete hash. The launcher rejects unknown builds and checks the mapped image before using native interfaces. Do not disable these checks to force compatibility.

## Investigate an update

Maintainers and AI agents should follow [PORTING_WITH_REA.md](../development/PORTING_WITH_REA.md) and the repository's [AGENTS.md](../../AGENTS.md). REA is an investigation tool, not an end-user requirement.

The [static comparison of 2.2.00 and 2.2.02](lightburn-2.2.00-2.2.02.md) shows how to screen a new build before porting its adapter.

Record static findings, standalone checks, and manual results separately. The [Taper Warp Tools manual checks](../../addons/taper-warp-tools/INSTALL.md#test-both-tools) describe what the user verifies in LightBurn.

Telegram Notifications is implemented for the exact 2.2.01 hash above and has been validated by the user in the rotary/split workflow. Protocol/service tests and a separate-process Qt 6.11.2 observer check passed. Automatic observation stays disabled on 2.1.04. Use the [manual notification checklist](../../addons/telegram-notifications/README.md#manual-checks) for other setups and future compatibility updates. This does not establish support for other controllers or fault paths.
