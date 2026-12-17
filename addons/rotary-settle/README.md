# Rotary Settle Delay

**Addons → Rotary Settle Delay** adds time for the workpiece to settle after the JCZ rotary reaches its next marking position.

1. Open **Rotary Settle Delay**, enable it, choose a duration in milliseconds, and save. It is disabled by default and the initial duration is 500 ms.
2. In LightBurn's **Rotary Marking** window, enable **Run Whole Shapes, If Possible** and use the native controls for the job.

The delay runs after a marking move on the rotary axis. Consecutive shapes at the same motor position, the final return to zero, and jobs with the whole-shape mode disabled use native timing. With whole-shape mode enabled, a shape larger than **Max Shape Size** can still be split. The delay applies after each actual marking move in that mode.

The settings are stored in the launcher folder's `taper-tools.ini`. The menu is available on the exact Windows x64 LightBurn 2.2.01 build. The wait is only active for the JCZ protocol.

## Verification

The maintainer validated the rotary delay in LightBurn 2.2.01 with addon 0.7.18. Run `build.cmd rotary-settle` from an x64 Visual Studio tools prompt for standalone timing and interruption checks.

With marking emission inhibited according to the machine's setup procedure, use a long delay and two shapes at different rotary positions. Check that the delay begins when the axis stops, Pause keeps the next shape pending until Resume, and Stop from the panel or external input cancels the pending shape. Confirm a new job starts with a fresh delay, and compare with the addon disabled and with **Run Whole Shapes, If Possible** disabled.
