# Swap Positions native compatibility

Static investigation: 2026-12-06. Target executable hashes remain those in [COMPATIBILITY.md](COMPATIBILITY.md). No LightBurn launch, process attachment, injection, UI automation, or installed-file modification was performed.

REA `open_binary` confirmed the installed 2.2.01 PE x64 target and SHA-256 `1c7c1d2d0843535bcd3188b569ca2b1ace5c1281eb0324de9aa881ebb65b4b3b`. Native function analysis returned `provider_unavailable`. The following findings use the previously matched PDB inventories, targeted local objdump disassembly, and the existing 2.1.04 backup; they are not REA decompilation results. Raw analysis files stay outside Git in the local `work` directory.

## Verified interfaces

| Interface | 2.1.04 RVA | 2.2.01 RVA |
| --- | --- | --- |
| `UndoMoveShapes(Shape*, Point2)` | `0x9aad0` | `0x1c5000` |
| `UndoMoveShapes::DoMove(const Point2&)` | `0xa0f00` | `0x1cb3e0` |
| `Shape::GetBounds()` | `0x2f77a0` | `0x5f3470` |

The exact constructor symbol is `??0UndoMoveShapes@@QEAA@PEAVShape@@VPoint2@@@Z`. The MSVC x64 call reads the temporary Point2 through R8 and copies its first two 32-bit float components to node offsets `+0x30` and `+0x34`. The constructor calls DoMove before returning: creating the node already applies the movement. The node also stores its timestamp at `+0x38`; the adapter reserves `0x40` bytes using the verified host allocator.

DoMove traverses its shape list, skips root objects with flag byte `+0x31` bit `0x02`, and skips type 3 objects with bit `0x08` in that same byte. The adapter checks those conditions before moving either object, preventing one-sided exchanges. DoMove dispatches the object's native translation virtual; the adapter does not assume its virtual slot is identical across builds (it differs between the inspected builds).

GetBounds uses the shape's ComputeBounds virtual at slot 5 and returns the Rect2 at `+0x68`. The existing Rect2 layout is four floats: x, y, width, height. The adapter explicitly computes bounds first for both individual shapes and groups to avoid stale cached centers. Group child traversal uses the existing verified child-list offset `+0xe8` and sibling-next offset `+0x08` to reject ancestor/descendant pairs.

## Atomic edit and ownership

The tool retains the two selected object pointers, records the current project and bounds, and rechecks them before applying. It uses the existing verified UndoGroup constructor, group node list at `+0x30`, and UndoSystem submission interfaces. Two native move nodes are attached to one group named Swap Positions. On an exception before submission, the group is undone and destroyed through the existing host interfaces. No selection replacement or object conversion is performed.

The explicit document-change event remains 1001, consistent with the existing bridge. Movement constructors also emit native selection/tool notifications. A same-center exchange skips movement and undo creation.

## Verification boundaries

Standalone tests check unequal dimensions, negative/fractional coordinates, degenerate path extents, opposite translations, round-trip exchanges, rigid internal offsets, coincident centers, invalid bounds, and the movement-flag predicate. Exact-profile tests assert the constructor RVAs for both builds.

The user confirmed Swap Positions in the LightBurn editor. The confirmation covers the tool workflow as tested by the user. The [manual checklist](../addons/swap-positions/README.md#verification) records additional scenarios for checking future builds, including guides, groups, Undo/Redo, and non-default pages.
