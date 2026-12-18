# Name + Logo native integration

## Scope

Version 0.6.0 adds a separately owned `addons/name-logo/` feature to the existing integrated bridge. Its text adapter is enabled only for LightBurn Windows x64 2.2.01, executable SHA-256 `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b`. Existing adapters for other addons/builds are preserved.

REA opened the installed binary for static investigation. Deep native analysis was unavailable in the configured provider, so matching local symbol inventory and disassembly supplied the interface evidence. No LightBurn process was launched, attached to or injected during this work. Proprietary binaries, symbols, raw disassembly and the user's sample project remain outside Git.

## Interfaces reviewed

| Interface | 2.2.01 RVA | Purpose |
| --- | --- | --- |
| `Shape::FullXForm` | `0x153200` | Resolve nested transforms into world coordinates |
| `Shape::SetXForm` | `0x1974a0` | Set a private logo clone's world transform for preview |
| `TextShape::Copy` | `0x5eafc0` | Clone an editable template; native object size `0x2a0` |
| `TextShape::operator=` | `0x5d5140` | Copy text/font properties and deep-copy owned path caches |
| `TextShape::SetString` | `0x6099c0` | Change the private clone's name and invalidate its outline |
| `TextShape::SetXForm` | `0x609fb0` | Apply world layout, then convert back to the source's parent coordinates |
| `TextShape::GetPath` | `0x5f70b0` | Rebuild dirty text outlines through the host font engine |
| `UndoEditTextShape` constructor | `0x1c38d0` | Edit existing text while keeping its native identity and parent |
| `UndoEditTextShape` deleting destructor | `0x1c9c30` | Verify ownership of the prepared text clone |
| `UndoEditTextShape::Undo / Redo` | `0x1d8520 / 0x1d1d40` | Restore the previous state / reapply the prepared state |
| `UndoMoveShape` constructor | `0x1c5000` | Move the existing logo, in the same Undo group |

The text edit node occupies `0x568` bytes. Construction applies the prepared clone to the original, stores the previous state, and takes ownership of the prepared clone at node offset `0x2c0`. The addon releases ownership only after construction returns. Undo rollback uses the existing native group interfaces.

Reviewed shape fields include the six-float local transform at `0x88`, parent at `0xb8`, text font height at `0x1d0`, text mode at `0x1e4`, native maximum-width/squeeze at `0x1f0/0x1f4`, actual text-on-a-path link at `0x218`, stored-backup flag/pointer at `0x220/0x228`, string at `0x250`, and the generated outline cache at `0x288`. The height field is corroborated by the float text-property Undo constructor and `GetHeightScale`. Generic parameter-size methods have different receiver assumptions and are **not** called by this adapter.

### 0.6.1: accept normal editable text with a saved backup outline

The initial adapter incorrectly treated a non-null `0x228` backup as text on a path, rejecting ordinary editable text saved with `HasBackupPath`. Static review of `TextShape::BuildPath` (`0x5e0820`) distinguishes these cases: the `0x220` flag and `0x228` pointer select a saved-outline copy, while the `0x218` link selects `BuildTextAlongPath`. The corrected gate checks only the actual path link and native text mode, with separate error messages.

Preparing a private text clone now clears its stored-backup flag and detaches/deletes its deeply cloned saved outline, as well as the generated outline cache. Otherwise BuildPath could reuse the old name's outline after SetString. The original remains unchanged during preview. Standalone regression checks accept normal text with a backup, reject actual text-on-a-path and native Variable Text, and verify that resetting a clone's backup leaves the original intact.

Only private clones have their outline cache discarded and font height/width properties changed during preview. Names are shaped by the host font engine. Final width compensation is a world-X transform, preserving Y. Before the edit is submitted, the text transform and logo translation are converted back through each object's parent transform. One grouped edit updates text and logo together.

## UI and safety of the editing workflow

The Qt panel uses host-runtime exports. `QDialog` is shown as a modeless tool window with a nested `QEventLoop`; `QDialog::exec` is not used, so the main editor remains enabled. Closing/parent destruction ends the loop and preview timer. A single active panel is permitted. Preview changes work on clones and never create document Undo entries.

Before Apply, the adapter verifies the current project, source root membership, matching selection, group child identities, unlocked state and captured text/transform/bounds fingerprint. It refuses changed sources and requests recapture rather than applying a stale template. Normal upright text with a vector-only logo is the supported initial scope.

## Verification status

The integrated DLL and launcher compile. Standalone tests cover fixed right edge, constant gap, logo size, vertical alignment with both Y orientations, long-name-only compression, parent matrix conversion, invalid dimensions, quoted CSV, semicolon CSV, TXT, headers/columns, accents, UTF-8 validation and malformed input.

Static evidence and standalone tests precede the user validation recorded below. The [manual checklist](../../addons/name-logo/README.md#manual-validation) covers additional scenarios.

## 0.7.0 flat JCZ batch adapter

| Evidence in the exact 2.2.01 image | Application |
| --- | --- |
| `MainWindow::on_pbFrame_clicked` at `0xa3fcf0` reaches the native modal `FrameAdvanced` | Open normal framing after placing the first prepared name. |
| The external-start branch of `FrameAdvanced::timerEvent` tail-calls `on_pbStart_clicked` at `0xb379a0`. That method reads `cbStopAt/sbStopAt` and compares `FrameAdvanced::jobCounter` at `0x1f77f38` | The native Stop At limit applies to both sources of Start. Close the limit at the current Count during preparation and at the end of the batch. Honor any existing lower limit. |
| The native Stop slot and external Stop set the frame's abort flag before stopping. The timer skips its Count increment when that flag is set | Keep the current record on Stop. Count each accepted advance once within the active Frame instance. Telegram announcements are independent of the batch. |
| `FrameAdvanced::RebuildShapes` at `0xae52c0` re-flattens the retained source shapes. `DeleteCachedJob` at `0xad1360` invalidates the previously generated job. `UpdateListPointer` at `0xaf9a50` chooses the current frame point list | Re-evaluate both text and logo, discard the previous job, and wait until the native timer submits the refreshed frame points before arming the next record. |
| `FrameAdvanced::timerEvent` compares fields `0xa8/0xb0` before submitting the frame point list and updates the last-submitted pointer. Tool-layers-only selects the list at `0x150` | Clear only the submission cache key before refreshing. Check that native framing selected the guide list when a T1/T2 guide is supplied. |
| The active device is checked against the JCZ protocol table. Native rotary and split checks read the current device settings. The selected-output toggle is the same control used by native framing | Limit the first adapter to flat JCZ with selected-only output. Verify the native retained framing shapes belong to the captured selection. |

The application observer watches the native Frame's Show, Hide, and Timer events. If the batch cannot establish Stop At, it closes that frame and consumes the timer event before pedal polling. Normal host event delivery continues for other cases. The addon temporarily manages the native Stop At and repeat controls for the lifetime of the frame. An independent sequence class drives the disconnected simulation and the production panel. It tracks the next regular index separately from reprints and can resume from a chosen row.

Native Count is the host's completion decision. The adapter halts on a disconnected device, inconsistent limits or count, changed selection, and a frame submission timeout. Physical marking quality and controller-specific failures that LightBurn itself counts as successful remain operator checks. The application-only validation covers state transitions and Qt observers. It does not establish hardware behavior.

## 0.7.1 artwork check between records

A manual flat JCZ test successfully engraved two consecutive names. The third record was blocked by the former exact artwork comparison. That comparison included the complete runtime QFont serialization and generated text bounds. Static review shows that the native outline builder can update the QFont's pixel size and spacing and regenerate cached bounds while evaluating the same editable text.

The revised check compares the literal text, font identity, authored text settings, transforms, and vector bounds. It allows 0.001 mm of numerical drift in positions and vector extents. Text outline bounds and the font rendering cache are left out. The frame submission and one-job limit still gate Start. Any detected change now identifies which part of the template changed. If the batch stops after a confirmed completion, the setup panel selects the pending record for recovery.

The user subsequently confirmed the Name + Logo engraving workflow with 0.7.1 on the flat JCZ setup. This confirmation applies to the engraving workflow. The report did not itemize Stop, reprints, or fixed tool-layer guide cases.
