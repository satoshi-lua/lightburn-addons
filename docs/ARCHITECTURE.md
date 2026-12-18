# Repository architecture

LightBurn Addons is the umbrella project. An addon directory owns its feature documentation, source, standalone tests, screenshots, and build outputs.

```text
lightburn-addons/
  README.md                  Addon catalog and project introduction
  INSTALL.md                 Installation entry point
  CONTRIBUTING.md            Contribution workflow
  ROADMAP.md                 Planned work and current status
  AGENTS.md                  AI-agent instructions
  build.cmd                  Root build entry point
  package.cmd                Explicit packaging entry point
  .github/                   Issue and pull request templates
  addons/
    taper-warp-tools/
      README.md              Feature guide and screenshots
      INSTALL.md             Setup, profiles, and manual checks
      src/                   Native bridge, launcher, UI, and geometry
      tests/                 Standalone C++ tests
      docs/screenshots/      Feature screenshots
      build.cmd              Build and run standalone tests
      package.cmd            Create an archive on explicit request
      build/                 Ignored compiler output and local runtime files
      dist/                  Ignored explicitly generated archives
    telegram-notifications/
      README.md              Bot setup and manual validation
      src/                   Bot API, Windows credentials, queue, Qt panel/observer
      tests/                 Synthetic API and optional standalone Qt checks
      build.cmd              Standalone notification checks
      build/                 Ignored test executables
    swap-positions/
      README.md              Center exchange workflow and manual checks
      src/                   Swap planning and native move/Undo integration
      tests/                 Standalone center/translation checks
      build.cmd              Standalone swap checks
    name-logo/
      README.md              Fixed-right-edge name/logo workflow and manual checks
      src/                   Layout, CSV/TXT parser, native text/Undo and modeless panel
      tests/                 Standalone layout, transform, CSV and UTF-8 checks
      build.cmd              Standalone name/logo checks
    rotary-settle/
      README.md              Rotary Assistant workflow and delay checks
      src/                   Assistant panel and native settle timer integration
      tests/                 Standalone wait and cancellation checks
      build.cmd              Standalone rotary settle checks
    rotary-shape-check/
      README.md              Shape-size workflow and manual checks
      src/                   Size comparison and native project/settings adapter
      tests/                 Axis and size-limit checks
      build.cmd              Standalone rotary shape checks
  docs/
    COMPATIBILITY.md          Shared compatibility entry point
    PORTING_WITH_REA.md       Static compatibility investigation workflow
    lightburn-2.2.01.md       Build-specific findings
    telegram-notifications-research.md
```

## Current runtime

Taper Warp Tools contains both warp dialogs and the current Addons menu integration. Its launcher verifies the selected LightBurn executable, creates a hash-specific backup, and loads a versioned bridge DLL. The bridge uses the matching native adapter and Qt bindings. It does not patch the executable on disk. Version 0.4.0 also mounts the separately owned Telegram addon from this bridge; the build produces one integrated DLL rather than a second independently injected module.

The launcher and bridge stay together in the addon's build or installation directory. Moving source files does not move installed preferences automatically; `taper-tools.ini` remains tied to the folder from which the user runs the launcher.

## Adding another addon

Use `addons/<addon-id>/` with a README describing the workflow, status, prerequisites, and verification boundaries. Add source and tests when implementation begins, then add the addon to the root catalog and build dispatch. A research note alone does not make an addon available.

The present native bridge remains inside Taper Warp Tools. Telegram's protocol, settings, queue, and event-observer implementation live in its own addon directory; its Qt panel currently uses the bridge's UI helpers. This is an explicit integration dependency, not dynamic plugin discovery. The bridge owns the single Addons menu and installs one Telegram observer. A later extraction of reusable Qt helpers and loader infrastructure should preserve those ownership rules rather than add a second menu or duplicate observers.

The notification worker and observer live for the host process. The bridge module is pinned while callbacks exist; main-window destruction detaches the observer and requests worker shutdown. Networking never runs on the GUI thread. Telegram credentials are saved in Windows Credential Manager, independently of the portable warp settings.

## Build entry points

`build.cmd` and `build.cmd taper-warp-tools` build the integrated launcher/bridge and run all addons' standalone tests. `build.cmd telegram-notifications` runs just Telegram's standalone checks and builds the optional Qt observer test. `build.cmd swap-positions` runs just the standalone swap checks. Outputs live under the corresponding addon. Unknown addon IDs fail without building anything. `package.cmd` still packages the integrated launcher through Taper Warp Tools and must be invoked explicitly.

Swap Positions is mounted in the same bridge and uses its exact-build profile, Qt helpers, selection access, and Undo interfaces. Its planning and native integration are owned by `addons/swap-positions/`. It moves existing objects without flattening them or changing the warp-tool profiles.

Standalone checks do not start LightBurn. Interactive validation belongs to the user and is recorded separately from compilation and static checks.

Name + Logo is mounted in the same bridge, after the selection and Qt helpers. Its layout, CSV parser and batch sequence are independent of Qt and LightBurn. A hash-gated native adapter clones editable text for previews, then uses one text-edit node and one logo-move node in a single Undo group. Flat JCZ batch mode observes the native Live Framing window and prepares records between jobs. The operator uses LightBurn's Start or foot switch. `build.cmd name-logo` runs the standalone checks. The `NameLogo/` section shares the existing INI.

Rotary Assistant presents shape validation, test pattern insertion, and settle settings in one native panel. The shape tools read the active device's rotary preferences for the check and pattern orientation. The settle observer independently filters the native rotary job timer during a JCZ whole-shape settling interval and leaves the input polling timer active. Delay settings use the existing INI section `RotarySettle/`. The individual checks remain available through `build.cmd rotary-shape-check` and `build.cmd rotary-settle`.
