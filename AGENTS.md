# Working on LightBurn Addons

Read [the architecture guide](docs/development/ARCHITECTURE.md) and [CONTRIBUTING.md](CONTRIBUTING.md) before changing the layout or adding an addon. The root README is the collection catalog. Shared launcher, bridge and executable profiles live in `runtime/`. Taper Warp Tools source, viewer, tests and screenshots live in `addons/taper-warp-tools/`.

Keep addon-specific code together. Extract shared infrastructure only when multiple implemented addons need it. Preserve local geometry and position profiles across updates.

Swap Positions source and tests live in `addons/swap-positions/`. Root `build.cmd` includes its tests; `build.cmd swap-positions` runs them independently. The native adapter uses the existing bridge profile and must preserve object identity, groups, selection, and one-step Undo. See [the native interface review](docs/compatibility/swap-positions.md).

Name + Logo source and tests live in `addons/name-logo/`. Root `build.cmd` includes its checks; `build.cmd name-logo` runs them independently. Its text adapter is restricted to the exact 2.2.01 hash; see [native findings](docs/compatibility/name-logo.md). Preserve editable text, parent transforms, logo dimensions and one-step Undo. Preview/Next must never mutate the document. List contents must not be logged or saved to preferences. Do not enable native Variable Text auto-advance without implementing synchronized logo placement.

Rotary Assistant validation, pattern insertion, and settle timing live in `addons/rotary-assistant/`. Run `build.cmd rotary-assistant` for the standalone checks. Preserve the existing `RotarySettle` settings and native Pause/Stop paths.

From an x64 Visual Studio tools prompt, root `build.cmd` builds the integrated launcher/bridge and runs all addons' standalone tests. Runtime outputs are in `addons/taper-warp-tools/build/`. Telegram source and tests live in `addons/telegram-notifications/`; `build.cmd telegram-notifications` runs its standalone checks. Do not contact a real bot or write credentials during automated tests. Use synthetic transports. Keep tokens and token-bearing URLs out of logs and source control. Do not generate ZIP files or run `package.cmd` unless the user explicitly requests packaging. Do not commit or push unless requested. Do not select or change the repository license without the maintainer's decision.

## Updating LightBurn compatibility

Use [the REA porting guide](docs/development/PORTING_WITH_REA.md) when a LightBurn update changes the executable, its Qt libraries, or the internal interfaces used by this extension. Start with the installed executable's SHA-256 and the last supported build. Reuse matching static evidence where available.

Keep each supported build bound to its exact executable hash. Check the native function signatures, object layouts, and Qt bindings before enabling a new build. Preserve the existing tool behavior and the previous build's support unless the user requests otherwise.

## Licensing boundaries

Cracking attempts are prohibited. Keep reverse engineering scoped to extension compatibility. Do not attempt to bypass, disable, or tamper with LightBurn's licensing, activation, trial limits, or paid feature restrictions. This prohibition also applies to proofs of concept and testing.

The user performs all interactive LightBurn checks. Agents may inspect files, compile the extension, and run standalone tests. Leave launching LightBurn, loading the DLL into LightBurn, and trying the tools in its editor to the user.

Keep LightBurn binaries, PDBs, raw disassembly, REA evidence bundles, and local runtime files outside Git and the portable ZIP. Record compatibility findings and their verification status in the repository as described in the guide.
