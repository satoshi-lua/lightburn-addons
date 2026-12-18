# Taper Warp Tools compatibility review for LightBurn 2.2.01

Taper Warp Tools 0.3.2 includes a profile for the installed Windows x64 executable with SHA-256 `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b`. Windows installer registration reports 2.2.01. The executable and PDB match on CodeView GUID `990ae889-f6c8-43a2-b6f5-b8c9a7f750ed`, age 1.

The baseline executable is 2.1.04 with SHA-256 `68a80dabab4b05c3773a231d3aaaa0adf64df61b4bee2aeced6fa369b0ef149b` and matching PDB GUID `2b1ad6e2-f984-4f8a-8538-f1962ab179fb`, age 1.

## Verified adapter addresses

RVAs relative to the loaded executable, derived by matching the 2.1.04 and 2.2.01 PDB symbols or inspecting the corresponding instructions in the native Taper Warp.

| Binding | 2.1.04 RVA | 2.2.01 RVA |
| --- | --- | --- |
| Shape list destructor | `0x1f3b0` | `0xedff0` |
| MinList::AddNode | `0x20570` | `0x118f20` |
| SendLaserEvent | `0x29480` | `0x1228f0` |
| UndoAddNewShapes constructor | `0x918a0` | `0x1bdae0` |
| UndoChangeSelection constructor | `0x92b50` | `0x1be910` |
| UndoDeleteShapes constructor | `0x97730` | `0x1c2240` |
| UndoGroup constructor | `0x99530` | `0x1c3c70` |
| UndoSystem::AddUndo | `0xa06d0` | `0x1cabc0` |
| UndoGroup::Undo | `0xae370` | `0x1d88c0` |
| PathShape::BuildPainterPath | `0x2e28c0` | `0x5ddbd0` |
| PathShape::ComputeBounds | `0x2eb8d0` | `0x5e68d0` |
| Shape::Flatten | `0x2f36f0` | `0x5ef750` |
| PathShape::LimitPrimLength | `0x3043b0` | `0x600b60` |
| TaperWarpDialog::Update | `0x6834c0` | `0xaf5940` |
| operator new | `0xcce530` | `0x11d0890` |
| Editor context pointer | `0x1948bb0` | `0x1f73f50` |
| Coordinate mode pointer | `0x1948e28` | `0x1f741d8` |
| Display unit multiplier | `0x194935c` | `0x1f7470c` |
| Display unit suffix | `0x1949368` | `0x1f74718` |
| Undo manager | `0x19493c8` | `0x1f74778` |
| CutSetting::IsFilled | `0x4cdea0` | `0x85dae0` |
| CutSetting::IsCut | `0x4cde10` | `0x85daa0` |
| GroupShape constructor | `0x2d9b70` | `0x5d3f30` |
| GroupShape::AddShape(Shape*, bool) | `0x2dd1b0` | `0x5d73a0` |
| GroupShape::ComputeBounds | `0x2eb570` | `0x5e6510` |
| QList<Shape*>::append(Shape*) | `0x83990` | `0x690170` |

## Static checks

- **Identity and guard.** REA opened both files as PE x86-64 and reported the full hashes. Its objdump evidence is `ev_a8b1ea4808b61cbe49b98a93a30f90b8b0d5509eefbafeff15e2919c2c69b792` for 2.2.01 and `ev_4d79e36bdce5385ff7013f73d34a6f236e4f74bb1fdaa75d50a02fb8c126daba` for 2.1.04. REA's deep PE provider was unavailable. The address and ABI checks used the matching PDBs, targeted local objdump and PE section reads. The Update guard is `48 8b c4 55 53 56 57 41 54 41 55` for 2.2.01 and `48 8b c4 48 89 58 10 48 89 70 18` for 2.1.04.
- **Menu and selection.** The executable contains `actionTaper_Warp`. The MainWindow metacall at RVA `0xa09d31` takes the editor selection at context +`0xe8`. SetShapes at `0xaedd40` copies the three pointer-sized fields of the Qt list and increments the 32-bit shared refcount. Flatten at `0x5ef760` calls virtual slot 1 for type, traverses group type 10 from +`0xe8` through sibling links at +`0x08`, skips bitmap type 7 and uses deleting-destructor slot 0. The PDB-backed bitmap, array and group type returns match the baseline.
- **Geometry and units.** The matching decorated symbols identify Flatten's output list and float tolerance, LimitPrimLength's float argument and ComputeBounds' member signature. LimitPrimLength and BuildPainterPath use the vertex list at +`0xf8` with a 28-byte stride. BuildPainterPath uses the caller-provided return buffer in RDX. Update reads the orientation byte at coordinate mode +3 and the unit multiplier as a 32-bit float. The native dialog constructor passes the unit suffix address as a QString reference.
- **Apply, Undo and Redo.** Update at `0xaf5cd7` through `0xaf5dee` uses the host allocator for a 0x50-byte UndoGroup and 0x40, 0x48 and 0x68-byte add, selection and delete nodes, respectively. The group constructor matches the inlined setup in Update, with the name at +`0x18` and the node list at +`0x30`. The native call sites confirm the constructor arguments and node order. The metacall at `0xa09d5a` submits the group to the undo manager on accept. Its cancel branch calls the group's Undo virtual before deleting it. Update emits document-change event 1001.
- **Qt.** The installed Qt6Core, Qt6Gui and Qt6Widgets DLLs report 6.11.2. All 90 decorated bindings and `imageformats/qsvg.dll` are present. The QObject-derived primary vtables inspected for the dialog, widgets, layouts and settings resolve deleting destructors at slot 3. Their destruction code is consistent with the bridge's object storage. QString and QByteArray access use the 24-byte Qt array-data layout. The QAction, QMenu, QAbstractButton and QDialogButtonBox metacalls use the expected member-function lookup, and Qt's callback path uses the slot reference count and implementation pointer. Plugin loading and object lifetimes in the editor require manual verification.

## Rotary Settle Delay

The matched executable and PDB identify `RotaryRunner_Galvo::timerEvent` at RVA `0xc12080`. The work timer ID is at dialog offset `0x10c`, and the external input polling timer is at `0x110`. The **Run Whole Shapes** control latches to `0xf1` when the job starts. The dialog vtable is at RVA `0x13aefd8`, and the JCZ protocol vtable is at RVA `0x13481f8`.

`RotaryRunner_Galvo::ExecuteStep` at RVA `0xad3fe0` enters state 3 after an accepted axis move. It enters state 6 after the axis stops and the device is idle, or directly when the next shape uses the same motor position. State 6 checks the native abort flag before generating cuts. The addon holds its work-timer events only when state 3 was observed on the same dialog and timer. Stop remains on the native path. If Pause was requested while settling, the adapter acknowledges it with the native paused flag and Resume label before the pending slice is submitted. Loss of connection or an open door cancels the pending slice.

The state machine has standalone timing and cancellation checks. The maintainer validated the rotary delay with addon 0.7.18. The manual confirmation did not itemize the interruption cases.

## Rotary Shape Check

Static inspection of the matching executable identified `Protocol_JCZFiber::GetGalvoRotarySettings` at RVA `0x8daa50`. It reads the active device preferences into a native structure. The axis at offset `0x08` selects X for zero and Y for one. Offset `0x49` holds `rotarySplitByShape`, and offset `0x54` holds `rotaryMaxShapeSize` in millimeters. The native rotary planner compares the shape span along that axis with the maximum and allows equality.

The adapter reads the editor selection and enumerates members of selected groups through the existing shape links. It guards selection replacement against a change in the active page or editor selection. The virtual `ContainsEnabledCuts` predicate and the existing tool-layer predicate filter non-output objects. The bridge's native `Shape::GetBounds` binding supplies document bounds. The report covers those bounds before the native rotary planner runs. The maintainer confirmed the Rotary Assistant workflow with addon 0.7.23.

Like `MainWindow::SelectOpenShapes`, the selection button uses `UndoUngroupSingleShapes` at RVA `0x1c6b60` for matching group members, followed by `UndoChangeSelection` with the resulting individual objects. The undo group first captures and clears the old selection so Undo can restore it after restoring any groups that were emptied by extraction.

The test pattern inserts six native rectangles and selects them with one undo group. It uses the current-layer getter at RVA `0x62db70`, as observed in `RectTool::BasicCreateShape`, and the existing rectangle constructor binding. The pattern is centered using the workspace dimensions at offsets `0xb8` and `0xbc` in the JCZ device settings, the same fields read by the rotary dialog.

## Verification status

For the 3D layer display, the PDB symbols and instructions in both exact builds confirm that `Shape::GetLayer` follows the `CutSetting*` at shape +`0x18` to the owner layer at setting +`0x58`. Flattening and compound splitting carry the setting across to the path. `IsFilled` recognizes fill and offset-fill sublayers, and `IsCut` recognizes line sublayers. The adapter reads these modes for the viewer. [Manual layer-mode check](../../addons/taper-warp-tools/INSTALL.md#3d-preview).

For group preservation, `UndoGroupShapes` allocates 0xf8 bytes for a group on both builds. The group constructor starts with the identity transform. `Shape::Flatten` recurses with the same transform argument and `FlattenToPath` reads the full parent transform from each leaf. `GroupShape::AddShape` appends to the tail of the group and sets the new parent. The adapter rebuilds the groups before passing the replacement selection to the existing add/select/delete undo pipeline.

- **Standalone:** The Windows x64 build and tests passed, including compensation, SVG preview, group preservation, both exact executable hashes, unknown-hash rejection, and mapped guard rejection. Standalone viewer checks covered first-frame readiness, both calibrated vessels, the measured fallback, studio settings, transparent PNGs, and portrait video frames.
- **Manual:** The maintainer confirmed that Taper Warp v2 and Dual Taper Warp work in LightBurn 2.2.01 with addon 0.7.10 and validated the integrated 3D studio update in 0.7.15. See the [manual checklist](../../addons/taper-warp-tools/INSTALL.md#test-both-tools) for project-page, Undo, Redo, and other scenario-specific checks.
