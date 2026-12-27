# Name + Logo

![Illustration showing fixed-right-edge layout and a sample CSV name](docs/screenshots/name-logo.png)

*Panel illustration with sample artwork and names.*

Lay out a variable name with a vector logo before it, keeping the **right edge of the name fixed**. This is useful for pens where different names must end at the same engraving position.

Available as **Addons → Name + Logo…** in the integrated 0.7.1 launcher. The native adapter targets the verified Windows x64 LightBurn **2.2.01** executable. The user validated the flat JCZ batch engraving workflow. Compilation and standalone checks passed. [Compatibility](../../docs/compatibility/README.md)

## Select a template

Select either:

- One group containing exactly two direct children: one editable text object and one vector logo or logo group.
- Two independent objects: one editable text object and one vector logo or logo group.

For batch framing, you can include one separate rectangle on a tool layer such as T1. Select it together with the pair. The tool layer's **Frame** switch must be enabled.

The logo can contain several grouped vector paths. Keep the text editable, upright and horizontal; unlock the selection. Images, text converted to outlines, text on a path, mirrored/rotated text and native Variable Text modes are not supported by this first version. The font used by the template must be installed.

Open **Name + Logo…**. The panel captures the template's current right edge, font height, vertical center and logo gap. **Use selected pair** captures a different selection or refreshes the template after an external edit. It does not change the artwork.

## Layout

- **Right edge X:** every applied name ends at this X position, in the editor's displayed units.
- **Logo gap:** distance between the logo's right bound and the text's left bound.
- **Text height:** font height; differences between letters can produce different visible outline heights.
- **Maximum name width:** limit for the name alone, excluding the logo and gap.
- **Compress long names in X only:** names exceeding the width are compressed horizontally. Shorter names retain their natural width. When disabled, names exceeding the limit cannot be applied.
- **Logo vertical offset:** position the logo on the canvas before opening the addon, or click **Use selected pair** to capture its new position. The slider starts at the captured offset and shows it in the editor's units. Drag right to raise the logo or left to lower it. Zero centers the logo on the name. The same offset is used for each name in a batch.

The preview displays the actual vector outlines and a dashed guide at the fixed right edge. Changing controls or choosing a name affects only the preview until **Apply**.

With a list loaded, **Compare with first and last records** displays additional examples ending at the same right edge. They are preview-only; Apply always uses the current record. Examples exceeding the width limit are omitted when compression is disabled.

## Manual names and lists

Use **Manual** to type a name. For a list:

1. Choose the CSV delimiter (comma or semicolon), then **Load CSV / TXT…**.
2. Choose whether the first row contains headers and select the name column, starting at 1. Press **Refresh list** after changing these controls.
3. Use **Previous / Next** to preview a record.
4. Press **Apply**, verify the artwork and framing, and engrave using LightBurn's normal controls.
5. Choose the next name and press **Apply** again before engraving it.

TXT files use one name per line, without a delimiter. Uncheck **First row contains headers** for a plain name list. Files must be UTF-8, at most 4 MB and 10,000 names. CSV quoted fields and escaped quotes are supported. Names must be nonempty, single-line text up to 512 UTF-8 bytes.

In manual use, **Next** changes only the preview. **Apply** prepares the current record on the canvas.

## Batch in Live Framing

1. Select the pair and load the CSV or TXT list. Choose the first record you want to engrave.
2. In LightBurn, enable **Cut Selected Graphics** and keep the batch artwork selected. Use a flat JCZ job with Rotary Mode and Split Marking off.
3. Click **Prepare batch and frame…**. The addon checks the layout of every name, applies the starting record, and opens the native Live Framing window. If you selected a T1/T2 rectangle, the red dot frames that fixed area and all names must fit inside it.
4. When the window says **Ready to engrave**, check the record and frame, then use LightBurn's **Start** or your foot switch. After LightBurn counts a completed job, the next name and logo replace the previous ones and the window updates its frame.
5. **Stop** during a job keeps the same record. **Repeat last** lets you prepare one extra copy of the last completed record, then returns to the regular queue. The batch ends at the last record. When reopening a batch, select the row from which you want to resume.

Batch mode uses LightBurn's **Stop At** between records so a new Start is accepted only after the current record is prepared and its updated points have been submitted for framing. The controls for **Repeat**, **Run Continuously**, and **Reset Count** are reserved while the batch is open. An existing lower Stop At limit still applies. Keep the pair in place during the batch. If you want to change its position, close the batch and recapture the selection.

## Simulate without engraving

Load a short list and click **Simulate batch…**. The simulation shows the actual name and logo outlines, and uses the same progression rules as the batch. Click **Simulate Start**, then **Simulate Finish** to advance or **Simulate Stop** to stay on the same record. Try **Repeat last**, then finish the remaining records. The simulation runs entirely in the panel and leaves the design on the canvas untouched. To inspect LightBurn's output geometry, apply individual records and use LightBurn's **Preview**.

## Apply and Undo

The panel stays open while the editor is usable. **Apply** edits the existing text and moves the existing logo in one Undo group. Font, editable text, object identities, groups and layers are retained. One **Undo** restores both objects; **Redo** reapplies the name and placement.

If you change the source objects, selection or project while the panel is open, capture the selection again before applying. After Undo/Redo, use **Use selected pair** to refresh the source. Closing the panel keeps changes already applied.

Layout preferences use a separate `NameLogo/` section in the existing `taper-tools.ini`. The logo's vertical offset comes from the selected artwork each time it is captured. The list remains in memory for the current panel session. Names and CSV contents stay out of preferences and logs.

## Build and checks

Root `build.cmd` builds the integrated runtime and runs all standalone checks. `build.cmd name-logo` runs the layout, text detection, input and batch state checks without launching LightBurn.

### Manual validation

The user confirmed flat JCZ batch engraving. The checks below document further scenarios and serve as a regression checklist for future builds.

Use a copy of a project first:

- Select a grouped pair, then repeat with separate text/logo objects.
- Apply short and long names. Confirm a constant right edge and gap, unchanged logo size and text height, and compression only when required.
- Test an accented name in the installed template font and compare preview with the resulting artwork.
- Place the logo above or below the name on the canvas and confirm the preview imports the offset. Move it again and use **Use selected pair** to refresh the preview. Repeat with non-mm units and a translated parent group.
- Load comma/semicolon CSV files and a TXT list, with and without headers. Verify **Next** alone does not change the canvas.
- Verify the panel leaves normal engraving controls usable, and the chosen name/logo stay in place during engraving.
- Verify one Undo/Redo restores/reapplies both changes; refresh the template afterward.
- Change the source or project while the panel is open and confirm Apply refuses a stale source.
- Simulate at least three records. Verify cancellation, a repeat between regular records, a repeat after the final record, and the end of the list.
- In flat JCZ Live Framing, verify that both Start and the foot switch use the displayed name, that Stop keeps the current name, and that a completed job changes both the frame and the next engraving geometry. Check both the regular frame and a selected fixed T1/T2 guide.
- Verify an extra pedal press during a transition or after the last row is ignored. Check that a pre-existing Stop At limit is preserved and that another addon still works after closing the batch.

See [native interface findings](../../docs/compatibility/name-logo.md) for the verification boundary.
