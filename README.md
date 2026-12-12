# Akrion

English | [简体中文](README.zh-CN.md) · [Apache-2.0](LICENSE)

Akrion aims to be an embedded-development tool that works out of the box and can be assembled around your needs. Waveforms, protocol decoding, and algorithm experiments are plugins. The official distribution preinstalls useful defaults; users can remove every functional plugin, keep the host, and install different capabilities.

## Why it exists

Lessons learned while debugging should save somebody else the same trouble. Akrion shares those tools while leaving their users in control. Correctness, responsiveness, and understandable behaviour come first. Keep code simple without making users handle the complexity that was omitted.

## Useful defaults, including the freedom to remove them

The default bundle contains serial acquisition, NDJSON decoding, waveforms, recording/replay, and algorithm demonstrations. It is installed on first launch. Users do not need to learn a plugin system to start working.

Official plugins use the public SDK. Every functional plugin can be disabled or uninstalled, leaving a valid empty host with plugin management and diagnostics. Removed plugins are never restored automatically. Advanced experiment comparison, algorithm-version tracking, and AI analysis are future optional extensions.

## Current implementation

The 0.3 development version uses the same native-plugin runtime in the GUI and CLI. Local package installation, removal, and enablement take effect after restart. Native modules must match the host's Qt/compiler build. There is no marketplace, scripting runtime, or live module unloading in this version.

The workbench puts the waveform in the center, with one tool at a time in the left sidebar and a collapsible channel inspector. It starts ready for a connection without automatically running a demo. Sidebar widths, visibility and selected panels are remembered. The settings button offers Light (the initial default), Dark, Follow system and Reset layout. Switching tools or themes does not stop acquisition or recording. Ctrl+B toggles the tool sidebar; Ctrl+, opens settings.

![Light workbench](docs/images/workbench-light.png)
![Dark workbench](docs/images/workbench-dark.png)

Existing waveform buffering, zoom, cursors, grouping, and discovery of channels actually present in data are retained. Existing run directories and `.akrion` archives remain readable. The workbench supports split resizing and tabs, without free docking or floating windows.

**Plugin API 2:** the panel descriptor replaces the API 1 panel call. Old native plugins must be rebuilt; they are rejected before loading. Existing users can explicitly choose **Restore defaults** in plugin management to install the matching official bundle, then restart. The application never silently restores removed plugins. Theme and layout settings live in `AKRION_HOME/appearance.json`; uninstalling a plugin retains its layout preferences.

## Quick start

The title bar is drawn by Akrion and follows the workbench theme. Drag unused title space to move, double-click to maximize/restore, and resize from the edges or corners. The top-right controls minimize, maximize/restore and close; right-click the title area for the Windows system menu.

Requires Qt 6.5+ Core, Gui, Qml, Quick, QuickControls2, SerialPort, CMake, and a matching compiler. On Windows the helper discovers a Qt MinGW installation; see `.env.example` to configure it.

```powershell
.\tools\qt.ps1 build
.\tools\qt.ps1 test
.\tools\qt.ps1 smoke
.\tools\qt.ps1 run
.\tools\qt.ps1 cli doctor --json
.\tools\qt.ps1 cli plugins list
.\tools\qt.ps1 cli init akrion.config.json
.\tools\qt.ps1 cli demo --config akrion.config.json --duration 10 --json
.\tools\qt.ps1 cli runs list --json
```

CLI and GUI share plugin settings. The CLI does not create visual panels.

```powershell
.\tools\qt.ps1 cli plugins install C:\path\to\trusted-plugin
.\tools\qt.ps1 cli plugins disable akrion.waveform
.\tools\qt.ps1 cli plugins uninstall akrion.algorithms
.\tools\qt.ps1 cli plugins restore
.\tools\qt.ps1 cli --safe plugins list
```

The GUI provides equivalent management controls. `akrion-gui --safe` starts only the host for recovery. Dependency removal reports affected plugins; `--cascade` confirms disabling them. Uninstallation preserves settings and experiment data. Package payloads already in use are retained on disk, but removed packages are not rediscovered on restart.

`AKRION_HOME` selects plugin state/packages/settings, `AKRION_STORE` selects experiment storage, and `AKRION_BUNDLES` overrides the default-bundle source. A local package contains `plugin.json`, a native library, and optional UI resources. Install trusted native code only: plugins share the process and are not crash or security isolated.

See [NDJSON protocol](docs/ndjson.md) for the default device protocol. The host is not restricted to NDJSON; third-party decoders use the public SDK.

## Architecture and direction

- [Architecture and lifecycle](docs/architecture.md)
- [Refactoring milestones and validation](docs/refactor-plan.md)
- [Plugin SDK and standalone example](docs/plugin-sdk.md)
- [Workbench validation, screenshots and performance](docs/ui-validation.md)
- [Previous plugin-refactor measurements](docs/validation.md)

These public documents supersede conflicting older internal designs; `docs/private` is not published. Further work focuses on real-device validation, plugin authoring, and default workflows. Marketplaces, scripts, and advanced experiments remain future work.
