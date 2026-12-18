# Swap Positions

![Illustration showing the two centers and the Swap action](docs/screenshots/swap-positions.png)

*Panel illustration with sample coordinates.*

Part of [LightBurn Addons](../../README.md). Exchanges the positions of two selected vector objects or vector groups, using each object's bounding-box center.

Introduced in the integrated 0.5.0 launcher and native bridge. Static native-interface checks cover both supported executable hashes, LightBurn 2.1.04 and 2.2.01 Windows x64. The user confirmed the tool works in the LightBurn editor.

## Use

1. Open LightBurn using the [shared launcher](../../INSTALL.md).
2. Select exactly **two** independent vector objects or groups on the current page. Each group counts as one object. Group a multi-object design first if it should move as a single design.
3. Open **Addons > Swap Positions...**. The dialog shows each selection's current center and its destination.
4. Click **Swap** to exchange the centers. **Cancel** leaves both objects in place.
5. A single **Undo** restores both original positions; **Redo** reapplies the exchange.

Different sizes are supported: the tool exchanges centers, not top-left corners. It translates the existing native objects rather than flattening them, preserving their size, rotation, curves, groups, and layer assignments. The existing selection stays selected.

A vector design and a guide rectangle can be exchanged in the same way. The rectangle is moved as an existing object; this tool does not create or delete guides or change layer visibility.

The tool reports selection-count errors, unsupported artwork, locked/non-movable objects, or a group selected together with one of its members. Images and 3D models are excluded. If the two centers already coincide, no movement or extra undo entry is created.

## Verification

Manual checklist for regression checks on future builds:

- Swap vectors with different widths and heights; verify both new centers.
- Swap a rotated group and an upright vector; confirm dimensions, angles, grouping, curves, and layers are preserved.
- Swap a vector with a T1 guide rectangle.
- Check Cancel, one-step Undo, and Redo, including on a non-default project page.
- Select zero, one, or more than two objects; verify that the explanation appears without modifying artwork.
- Check objects whose centers coincide and objects that cannot be moved.

Run root `build.cmd` for the integrated build and all addon tests. `build.cmd swap-positions` runs this addon's standalone tests only. These checks exercise center exchange, rigid translations, invalid bounds, and native movement-flag rules without starting LightBurn.

Native compatibility findings are recorded in [swap-positions-compatibility.md](../../docs/compatibility/swap-positions.md).
