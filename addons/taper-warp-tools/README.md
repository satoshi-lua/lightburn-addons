# Taper Warp Tools

Part of [LightBurn Addons](../../README.md).

An unofficial extension that pre-compensates vector designs for engraving on tapered drinkware. Its tools appear in the **Addons** menu at the end of LightBurn's menu bar, after **Help**.

> This project aims to extend LightBurn's capabilities and make it easier to use, with respect for LightBurn and the work of its developers.

- **Taper Warp v2** uses a virtual reference rectangle so you can position the design within the engraving area.
- **Dual Taper Warp** models straight sections at the top and bottom and an adjustable curved transition between them.

Both tools have a **Deformation** slider from **0%** (original shape) to **100%** (full compensation). The 2D preview, 3D viewer, and Apply use the same amount. Geometry profiles save it, and profiles created before the slider default to 100%. In Dual Taper Warp, **Curve strength** controls the shape of the transition separately.

Both tools preserve the design height, save their settings separately, and let you compare the compensated preview with the original. **Apply** preserves selected groups and nested groups in one LightBurn undo step. Text is converted to paths. Select vector artwork to use either tool.

To place a design at a saved position without warping it, clear **Apply compensation**, choose a position profile, and enable **Place at saved position**. Translation preserves the original objects. A placement with rotation uses subdivided paths while keeping the original proportions.

Both warp dialogs open with a **3D** preview of the selected vectors on the vessel. Geometry, design position, and compensation update in place while the camera stays at its current angle and zoom. Switch to **2D** to check the flat design and dimensions. Line layers show strokes, and Fill and Offset Fill layers show solid areas with holes preserved within each layer. Drag to orbit, scroll to zoom, or toggle **Show compensation** to compare the results before clicking **Apply**.

The dialog keeps its layout while the 3D preview loads. The loading message clears when the vessel's first frame is drawn. If the artwork exceeds the engraving height, the preview reports the size issue.

**Scene** switches between **Mist**, **Gallery**, and **Graphite** at the current viewing angle. **Vignette** darkens the scene edges. The preview uses a higher internal resolution to smooth curved edges and keep engraved details clear. The vessel color, scene, and vignette settings are remembered separately for each tool.

**Export preview** saves the current viewing angle as a PNG. **Export multiple previews** saves four PNGs at 0°, 90°, 180° and 270° in a new subfolder of the selected destination. Each PNG shows the current color and engraving, tightly cropped to the vessel on a transparent background.

**Export 360° video** makes a silent six-second portrait MP4 (1080 × 1440, 30 fps) with one full turn from the front. It uses the selected scene and vignette, the vessel color, and preview compensation. Windows Media Foundation encodes the lossless rendered frames to H.264 High Profile at a target of 14 Mbps.

For **Front and back**, group each design separately and select both groups before opening either tool. The 3D viewer shows each design at its own height, centered at 0° and 180°. Use **Swap faces** to change the assignment, or **Align centers** to align their heights. **Export front and back** saves two transparent PNGs, and the video shows both faces in one turn. Two-face mode is for preview and export. Clear **Front and back** to treat both selected objects as one design in the standard warp workflow.

The 3D vessel follows the panel measurements, including when using the optional reference meshes. The lid, metal ring, and base sit outside the engraving area. The Taper Warp v2 model adds a 3.5 mm lid, a 10 mm ring, and a 13.5 mm base. The lid and ring use the upper diameter, with a 0.1 mm shoulder overhang on each side of the body. Dual Taper Warp uses a 14 mm lid, a 9.6 mm ring, and a 20 mm base.

Each tool can save its own geometry profiles. Both tools share engraving-position profiles, which capture the center of the current selection and the chosen placement rotation. Enable **Place at saved position** to rotate the warped result by the chosen angle and center it at that position. One **Undo** reverses the warp, rotation, and placement.

**Place Geometry Reference…** adds a movable T1 rectangle to the canvas for calibrating an engraving position. Profiles saved from the rectangle keep the artwork's **Distance from top** relative to the engraving area.

## Screenshots

These screenshots show the 2D preview and placement workflow.

**Dual Taper Warp** previews compensation across three vessel zones. The dialog shows the selected geometry and engraving position profiles.

![Dual Taper Warp with saved geometry and position profiles and a three-zone vessel preview](docs/screenshots/dual-taper-warp.png)

**Place Geometry Reference** lets you move or rotate the T1 rectangle on the LightBurn canvas. Select **Confirm Position** when it is in place.

![Selected horizontal T1 rectangle on the LightBurn canvas beside the Confirm Position and Cancel buttons](docs/screenshots/place-geometry-reference.png)

**Save Position Profile** shows the captured coordinates and rotation so you can check them before naming the profile.

![Save Position Profile dialog showing the captured X and Y coordinates and a 90-degree counterclockwise rotation](docs/screenshots/save-position-profile.png)

**Taper Warp v2** shows the compensated design inside the virtual reference rectangle. The selected position profile controls where the result goes on the canvas.

![Taper Warp v2 with a virtual reference rectangle, Distance from top control, and saved engraving position](docs/screenshots/taper-warp-v2-dialog.png)

Open either tool from **Addons**. This menu also contains **About LightBurn Addons…** with the extension version and contact information.

Version 0.4.0 mounts [Telegram Notifications](../telegram-notifications/README.md) in the same menu and bridge. It has separate settings in Windows Credential Manager and does not change warp or placement profiles.

## Compatibility

The Windows x64 launcher verifies the full executable SHA-256 and checks the mapped image before loading the extension.

| LightBurn | Executable SHA-256 | Verification |
| --- | --- | --- |
| 2.1.04 | `68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b` | Existing adapter carried forward |
| 2.2.01 | `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b` | Integrated 3D studio update user-validated with addon 0.7.15. Static checks and standalone tests passed. |

See the [installation guide](INSTALL.md) for local builds, optional portable installs, profile preservation, and manual test steps. See the collection-wide [compatibility guide](../../docs/COMPATIBILITY.md) for verification boundaries.

## Build locally

Install Visual Studio 2022 or Build Tools with the x64 C++ tools and Windows SDK. Open **x64 Native Tools Command Prompt for VS** in this addon folder (`addons/taper-warp-tools/`). Root `build.cmd` delegates to this script as well.

```bat
build.cmd
```

The script builds the launcher and DLL in `build/` and runs the compensation, preview and build-profile tests without starting LightBurn. Building requires neither the Qt SDK nor any LightBurn files. Packaging is optional. Only when an archive is explicitly needed, create the portable ZIP and its SHA-256 checksum from this addon folder:

```bat
package.cmd
```

The package is written to `dist/`.

See the [REA porting guide](../../docs/PORTING_WITH_REA.md) for updating the adapter when LightBurn releases a new build.

## Contact

For questions or feedback, use the [issue templates](https://github.com/satoshi-lua/lightburn-addons/issues/new/choose).
