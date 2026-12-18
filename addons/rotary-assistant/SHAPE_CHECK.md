# Rotary Shape Check

1. Open the project and configure **Max Shape Size** for the active JCZ Galvo device in **Rotary Marking**. Close the Rotary Marking window to save the setting.
2. Select the artwork to check. Choose **Addons → Rotary Assistant** and click **Check Selection**.
3. Review the rotary axis, configured limit, and number of oversized shapes. **Select Oversized Shapes** replaces the current selection with the matching objects. It separates matching group members when needed. A single Undo restores the grouping and the previous selection.

The check covers the current selection, including individual shapes inside selected groups. It skips tool layers and layers with Output disabled. An empty selection prompts you to select artwork. The span is measured along the configured rotary axis. For example, a 38 × 100 mm shape fits a 40 mm limit on X and exceeds it on Y. A shape exactly at the limit fits. Oversized group members that LightBurn cannot separate, such as locked objects, are counted and reported separately.

LightBurn still builds and orders its rotary marking blocks, including how it groups shapes across global passes. The check reads the project and device settings without starting a job.

## Verification

The maintainer confirmed the Rotary Assistant workflow on LightBurn 2.2.01 with addon 0.7.23. Run `build.cmd rotary-shape-check` from an x64 Visual Studio tools prompt for standalone checks of shape limits and test pattern geometry.

To verify in the editor, set a 40 mm maximum on rotary axis Y. Select a 38 × 100 mm rectangle and a 100 × 38 mm rectangle on an output layer, leaving a third oversized rectangle outside the selection. The report should count only the two selected shapes, and the button should select only the first rectangle. Switch to X and repeat. Group the two rectangles, select the group, and verify that the button selects the individual oversized member. Use Undo to restore the group and its selection, including the case where selecting the matches emptied the group. Verify that Close preserves the current selection and grouping. Include a T1 guide and a shape on a layer with Output disabled and confirm neither is counted or selected.
