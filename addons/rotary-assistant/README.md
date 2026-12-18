# Rotary Assistant

Open **Addons → Rotary Assistant** to check artwork against the active JCZ Galvo device's rotary axis and maximum shape size, and configure the wait after rotary positioning.

![Illustration showing shape validation, test pattern insertion and delay settings](docs/screenshots/rotary-assistant.png)

*Panel illustration with sample settings and validation results.*

## Check shape size

Select your artwork before opening the assistant. Click **Check Selection** to count oversized shapes. **Select Oversized Shapes** closes the assistant and selects those individual objects, separating them from their groups when needed. Run the check whenever you need to, including with the delay disabled. [Shape-size checks and selection details](SHAPE_CHECK.md).

## Maximum shape size test

1. Open a test project and choose a marking layer. In **Rotary Assistant**, click **Insert Test Pattern**. Six independent rectangles are inserted and selected at the center of the workspace on the current layer. Their lengths are 20, 25, 30, 35, 40 and 45 mm along the configured rotary axis.
2. For the test, use Fill with one pass and a scrap vessel with the same finish. Set **Run Whole Shapes, If Possible** and use a temporary **Max Shape Size** of 50 mm so all six bands can run whole.
3. Compare each band's center and edges. The longest band with even tone and edge definition gives a working maximum for that vessel, lens and setup.

The button prepares artwork for the test. LightBurn's normal controls handle the marking job and its settings. One Undo removes the pattern and restores the previous selection.

## Rotary settle delay

1. Enable the delay, choose a duration in milliseconds, and click **Save Delay**. The default is off with a duration of 500 ms.
2. In LightBurn's **Rotary Marking** window, enable **Run Whole Shapes, If Possible** and use the native controls for the job. The saved delay applies in subsequent jobs without opening the assistant.

The delay runs after a marking move on the rotary axis. Consecutive shapes at the same motor position, the final return to zero, and jobs with the whole-shape mode disabled use native timing. With whole-shape mode enabled, a shape larger than **Max Shape Size** can still be split. The delay applies after each actual marking move in that mode.

The delay uses the existing `RotarySettle` settings in the launcher folder's `taper-tools.ini`. The menu is available on the exact Windows x64 LightBurn 2.2.01 build. Both tools support JCZ Galvo.

## Verification

The maintainer validated the rotary delay in LightBurn 2.2.01 with addon 0.7.18 and confirmed the Rotary Assistant workflow with addon 0.7.23. Run `build.cmd rotary-settle` from an x64 Visual Studio tools prompt for standalone timing and interruption checks.

Verify that the selection check works with the delay off. Save a different delay, reopen the assistant, and confirm that the saved value and switch are displayed.

In a test project, insert the pattern with the rotary configured on X and on Y. Check the lengths in the editor, confirm the six rectangles are selected on the active layer, and use Undo to remove them.

With marking emission inhibited according to the machine's setup procedure, use a long delay and two shapes at different rotary positions. Check that the delay begins when the axis stops, Pause keeps the next shape pending until Resume, and Stop from the panel or external input cancels the pending shape. Confirm a new job starts with a fresh delay, and compare with the addon disabled and with **Run Whole Shapes, If Possible** disabled.
