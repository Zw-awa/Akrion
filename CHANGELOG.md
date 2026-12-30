# Changelog

User-visible changes follow [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- Switch between English, Simplified Chinese and the system language in **Settings → Language**. The workbench remembers the selection across restarts and preserves active recordings.
- Choose the Windows setup language before installation. The installer preselects the system language and remembers the choice for uninstall.

- Connect a serial device or start a demo, inspect live waveforms, then record and replay the session.
- Windows x64 downloads include a per-user installer with a Start menu shortcut and a portable ZIP. Both include the workbench and the `akrion.exe` CLI.
- Install, disable or remove local plugins from the workbench or CLI. Use `--safe` to open the host for recovery. Changes take effect after a restart.
- Choose a light, dark or system theme and keep sidebar sizes and panel selections between launches.

### Changed

- Native plugins now require API 2. Rebuild third-party plugins with the matching Qt and compiler kit. To upgrade the official plugins, choose **Plugins → Restore defaults** and restart. Existing run directories and `.akrion` archives remain readable.
- `akrion doctor --json` reports the application version alongside the build ID and plugin status.
