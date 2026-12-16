# Install Taper Warp Tools

1. Check that you have one of the exact **Windows x64** builds listed below.
2. For a local source checkout, run root `build.cmd` from an x64 Visual Studio tools prompt and use `addons/taper-warp-tools/build/`. If using a portable archive, extract it to a fresh writable folder, such as a folder in Documents. Keep `TaperWarpTools.exe`, `native_bridge_v0716.dll`, and the `viewer/` folder together.
3. Save your work, close LightBurn, and run `TaperWarpTools.exe`. If the launcher cannot find LightBurn in the default location, it opens a file picker. If you have multiple installations, pass the path to the one you want to use.
4. In LightBurn, select vector artwork and open **Addons → Taper Warp v2** or **Addons → Dual Taper Warp**. The **Addons** menu appears after **Help**.

| LightBurn | Executable SHA-256 |
| --- | --- |
| 2.1.04 | `68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b` |
| 2.2.01 | `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b` |

To specify a different LightBurn location, open Command Prompt in the launcher folder and run the launcher with the full path.

```bat
TaperWarpTools.exe "D:\Apps\LightBurn\LightBurn.exe"
```

The launcher creates and verifies a local copy of `LightBurn.exe` in a hash-specific folder under `backups/` before loading the tools. The extension saves preferences in `taper-tools.ini`. If a check fails, record the exact step and check `launcher-error.log` and `bridge.log` in the launcher folder.

## Update without losing profiles

Geometry and engraving-position profiles are stored in `taper-tools.ini` beside the launcher. If you continue using the same launcher folder, keep that file in place. If you move to a new folder, close LightBurn and copy the existing `taper-tools.ini` into the new launcher folder before using the tools. Keep a copy of the old settings until you have checked the profiles. Do not overwrite your settings with someone else's file.

REA is not required to build or use these tools. It is used by maintainers to investigate new LightBurn builds.

## Test both tools

### 3D preview

1. Open either warp dialog and confirm that **3D** is selected. The loading message should clear in place when the vessel appears. Set the geometry and **Distance from top** while the preview shows the vector on the vessel.
2. Drag to orbit or scroll to zoom. Change the distance and deformation, and verify that the preview updates at the current angle and zoom. Switch to **2D** to check dimensions, then return to **3D** and check the same camera position.
3. Enter geometry that is too short for the selection. Check that the preview explains the problem, then restore valid geometry and confirm that the preview returns.
4. Clear **Apply compensation**. Check that **Show compensation** clears and that toggling it inside **3D** only changes the preview. Click **Cancel** and verify the design in LightBurn is intact.
5. Change **Vessel color**, **Scene**, and **Vignette**, reopen the tool, and check that the settings persist. Use **Export preview** from an oblique angle and **Export multiple previews** with wraparound artwork. Open the PNGs and check the transparent background, close crop, color and engraving. The multiple export should contain four images at 0°, 90°, 180° and 270°.
6. With wraparound artwork, select **Export 360° video** and play the resulting MP4. Check one complete upright turn starting at the front, with the same scene, color, and engraving as the preview. Cancel a second export and check that you can start again and that no partial MP4 was saved.
7. Preview a design with a Line layer and a Fill or Offset Fill layer. Check that the filled layer is solid and that contours nested on that layer retain their holes.
8. Select two separate groups with visibly different designs and open either tool. Check the thumbnails and **Swap faces**. Change one height, align the centers, and export both PNGs. Confirm the video shows both designs within one turn. Clear **Front and back** to return to the single-design workflow.

The preview uses LightBurn's bundled Qt WebEngine and requires WebGL support. Its local snapshot is removed when the dialog closes. If a snapshot is left behind, previews older than 24 hours are cleaned up when you open another preview.

The included viewer generates both vessel shapes directly from the panel measurements and the [documented lid, ring, and base dimensions](README.md). A compatible `taper-warp-models.js` beside the viewer files can supply optional reference meshes for a local installation. The viewer adapts those meshes to the same measurements while preserving their surface details. Keep any third-party mesh use within the terms of its license.

### Saved profiles

Set the vessel measurements and use **Save as…** under **Geometry profile**. **Update** saves the current measurements to the selected profile. Set **Distance from top** for each design.

With **Apply compensation** enabled, compare **Deformation** at **0%**, **50%**, and **100%** in the panel and the 3D viewer. In Dual Taper Warp, change **Curve strength** separately and verify that the vessel profile still shows its transition at 0% deformation. Save and reload the geometry profile to check that the deformation amount is restored.

To save a placement, first move the selected artwork to the desired engraving spot in the editor. Open either tool, choose **Placement rotation**, and use **Save as…** under **Engraving position**. **Update** saves the current artwork center and selected rotation to the selected profile. When **Place at saved position** is enabled, **Apply** warps the design in its original orientation, then rotates and centers it at the saved point. The preview shows the warp in the vessel's upright reference. Profiles are stored in the local `taper-tools.ini`. Position profiles from 0.3.3 load with a rotation of 0°.

For a manual check, save a position in one tool, then select upright artwork in a different spot and use the saved position from the other tool. With **90° clockwise**, verify that the top of the design ends up on the right and its center matches the saved location. Repeat with **90° counterclockwise** and check that the top ends up on the left. **Undo** should restore the original geometry, orientation, and location in one step. **Redo** should restore the warped artwork at the saved position and angle.

Repeat the placement check with **Apply compensation** cleared. At **0°**, verify that groups and editable text move as their original objects. With **90° clockwise**, verify that the placed outlines retain their proportions and that one **Undo** restores the original selection and position.

### Place a geometry reference

1. Select artwork and open either warp tool. Load the vessel geometry and choose **Placement rotation**.
2. Click **Place Geometry Reference…**. The warp dialog closes temporarily and a floating panel opens. LightBurn selects a real rectangle on tool layer **T1**, sized to the current reference height by 30 mm and oriented for the selected rotation.
3. Drag the selected rectangle or rotate it using the canvas controls. Click **Confirm Position** to save its final center and rotation, then name the position profile. The tool supports quarter turns in either direction and a 180° turn. **Cancel** removes the rectangle and returns to the warp dialog. The native placement edits appear in LightBurn's undo history.
   If **T1** was hidden, the tool shows it during placement and restores its original visibility when you confirm or cancel.
4. To check the offset, set **Distance from top** to a known value and apply the saved profile. The design's top should sit that distance from the reference area's top end after the selected rotation. With **90° clockwise**, the top end is on the right.

### Warp and undo checks

1. Create a disposable project with asymmetric vector artwork on two layers. Include a group and note the artwork's dimensions, position and layers.
2. Select the artwork. Verify that both entries appear in **Addons** after **Help**. Open **Taper Warp v2**, set different top and bottom diameters, and use a reference height larger than the artwork. Move the design vertically within the reference area. Check the units, upright orientation and original comparison. Click **Cancel** and verify the project is intact.
3. Reopen **Taper Warp v2** and click **Apply**. Verify the warped outlines, unchanged height, selection, layers, and groups. Include a nested group and a separate object in the same selection. Use **Undo** once to restore the original artwork, then **Redo** once to restore the warped result.
4. Undo the warp to start from the original artwork. Repeat **Cancel**, **Apply**, **Undo** and **Redo** with **Dual Taper Warp**. Use nonzero straight sections and change the curve setting so you can identify the transition in the preview and the result.
5. On a build with project pages, repeat **Apply**, **Undo** and **Redo** with each tool on a non-default page. Check that the edit stays on that page.

To use LightBurn without the extension, close it and reopen it from its usual shortcut. To remove the extension, close LightBurn and delete the launcher folder after saving any backups or preferences you want to keep.
