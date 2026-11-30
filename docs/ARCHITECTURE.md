# Repository architecture

LightBurn Addons is the umbrella project. Each addon owns its source, tests, documentation, screenshots, and build outputs under `addons/<addon-id>/`.

Taper Warp Tools lives in `addons/taper-warp-tools/`. Its native bridge owns the Addons menu after Help. The root README is the catalog; `CONTRIBUTING.md` describes contributions and `.github/` contains issue and pull request templates. Compatibility investigations live under `docs/`.

Root `build.cmd` delegates to the Taper Warp Tools build and standalone tests. Outputs live under the addon in ignored `build/` and `dist/` directories. Packaging is a separate explicit action. Building does not launch LightBurn.

The launcher and bridge remain together. Preserve `taper-tools.ini` when changing launcher folders. A future shared runtime should own menu registration so addons do not create duplicate menus or conflicting observers; the current bridge is not a general plugin-discovery API.
