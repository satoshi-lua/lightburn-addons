# Static comparison of LightBurn 2.2.00 and 2.2.02

Both samples came from signed Windows installers in the official release catalog. The installers were extracted without running them. REA confirmed that both application executables are Windows x64 PE files. The comparison used the exact 2.2.01 executable and its companion Qt DLLs as a reference. [Official release catalog](https://release.lightburnsoftware.com/LightBurn/Release/)

| LightBurn | Extracted executable SHA-256 | Runtime profile |
| --- | --- | --- |
| 2.2.00 | `ad094c3c6ab5c0a315e0dd1eb6b587619b87e037de11b1385c1248411f71ce89` | Local 0.7.29 candidate for Taper Warp Tools and Swap Positions |
| 2.2.02 | `bf22bcfdc4f5a46b64345e25c347eb88d75c6e900a0c334083c0441e2b67a443` | Local 0.7.28 candidate for Taper Warp Tools and Swap Positions |

The 2.2.01 Update guard differs at the recorded RVA in both samples. The tested Qt exports are present in both. Four of the five checked Qt DLLs are byte-for-byte identical to the reference. Qt6Core differs and still exports the sampled symbol.

| Addon | 2.2.00 | 2.2.02 |
| --- | --- | --- |
| Taper Warp Tools | One of three sampled code windows has a unique exact match elsewhere | One of three has ambiguous exact matches elsewhere |
| Swap Positions | Two of three sampled code windows have unique exact matches elsewhere | Two of three sampled code windows have unique exact matches elsewhere |
| Name + Logo | One of three sampled code windows has a unique exact match elsewhere | One of three sampled code windows has a unique exact match elsewhere |
| Rotary Assistant | One of two sampled code windows has a unique exact match elsewhere | Neither sampled code window has an exact match |
| Telegram Notifications | All three sampled device table windows differ at the original RVAs | All three sampled device table windows differ at the original RVAs |

The initial [checker](../../runtime/compatibility/check_lightburn.py) compared raw 32-byte windows. A unique match is a lead for follow-up analysis. The absence of a match can be caused by different instructions or by changed address operands.

## Symbol-backed verification

The official installers include PDBs. Their GUID and age match the PE debug directories for 2.2.00 (`3ea7c6e8-2b80-4239-83f1-69b559de8ff9`, 1) and 2.2.02 (`ea83d68d-da64-4c23-8764-121134b922f0`, 1). The [symbol comparison tool](../../runtime/compatibility/compare_lightburn_symbols.py) finds 35 of 40 shared profile entries at unique addresses by public names in both versions. The other five references agree across the relevant instructions in the Taper Warp dialog and MainWindow code for each build.

The profiles use the Update guards at RVA `0xae7430` for 2.2.00 and `0xb20f40` for 2.2.02. Each guard is paired with the exact executable hash. Swap Positions' native move constructor, bounds accessor, and Undo submission retain the same instruction sequences after address operands are normalized. The 2.2.00 checks also confirmed the path vertex list, group child list, Undo group list, and created rectangle pointer at their expected object offsets. Both builds contain the 149 Qt symbol names checked for the shared runtime and both addons, and the same Qt SVG plugin as 2.2.01. The public PDBs omit private type layouts, so the object field evidence comes from disassembly.

## Editor validation pending

The local 0.7.29 build enables **Taper Warp v2**, **Dual Taper Warp**, and **Swap Positions** on both exact candidate executables. **Name + Logo**, **Rotary Assistant**, and **automatic Telegram notifications** still require 2.2.01.

On a disposable project, confirm the Addons menu opens, apply both warp tools to a grouped design, and check its orientation, layers, and preview. Test the geometry reference and check Undo and Redo. Then swap two shapes of different sizes and verify their centers and Undo. These checks can be performed with the laser disconnected.
