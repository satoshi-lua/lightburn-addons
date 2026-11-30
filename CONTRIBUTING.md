# Contributing to LightBurn Addons

Contributions can be small: a clear bug report, a checked translation, improved instructions, or a manually verified compatibility result is useful.

## Before you begin

Read the [addon catalog](README.md#addons), [roadmap](ROADMAP.md), and [compatibility notes](docs/COMPATIBILITY.md). For a new addon or a substantial change, open a proposal describing the user workflow and expected behavior before investing in implementation.

An open-source license has not yet been selected. Discuss intended contribution and redistribution terms with the maintainer before submitting substantial code or assets. Do not assume a license or add one without the maintainer's decision.

## Report a bug

Use the bug report template. Include the addon version, LightBurn version and exact executable SHA-256, Windows version, steps to reproduce, expected behavior, and observed behavior. For device-related behavior, include the controller model. A screenshot or a small original example helps when it demonstrates the problem.

Remove bot tokens, credentials, personal information, and private artwork from attachments and logs. Never upload LightBurn executables, DLLs, PDB files, raw disassembly, or REA evidence bundles.

## Work on the code

1. Keep addon-specific code, tests, build scripts, and screenshots in `addons/<addon-id>/`.
2. Keep changes focused. Preserve existing settings and behavior unless the change explicitly calls for a migration.
3. Run `build.cmd` from the root in an x64 Visual Studio tools prompt. It builds the integrated tools and runs both addons' standalone tests without launching LightBurn. Telegram tests use fake responses, never real bot credentials or network sends.
4. Update the affected addon documentation and shared compatibility notes when behavior or support changes.
5. In the pull request, explain the user-visible change, checks performed, and any checks still pending. Distinguish static evidence, standalone tests, and manual verification.

Building does not package a release. Run `package.cmd` only when a portable archive is explicitly needed; its output goes to the selected addon's `dist/` directory. AI agents must not generate archives unless the user requests them.

## LightBurn compatibility

Follow the [REA porting guide](docs/PORTING_WITH_REA.md). Keep version-dependent interfaces bound to exact executable hashes, preserve previous build support, and keep proprietary analysis inputs outside the repository. Never attempt to bypass licensing, activation, trial limits, or paid features.

The user performs interactive LightBurn checks. AI agents must not launch LightBurn, load an addon into it, or operate its editor. Record what needs manual validation instead.

## Community discussions

Be respectful, describe observable behavior, and make reports easy for others to reproduce. Review ideas and code on their merits. Do not post other people's private information or copyrighted artwork without permission.

For questions that should remain private, contact [motar2kfan@gmail.com](mailto:motar2kfan@gmail.com).
