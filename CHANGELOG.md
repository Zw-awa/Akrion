# Changelog

User-visible changes follow [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Fixed

- Dialog footers preserve the rounded corners and bottom border in both themes.
- Settings refreshes the backup timestamp when opening Data and confirms successful backups and restores.

## [0.3.0-rc.3] - 2026-12-12

### Added

- Open the profile folder and back up or restore language, theme, update channel and layout from **Settings → Data**.

### Fixed

- Saving workbench preferences preserves unknown top-level fields and reports conflicting edits from another instance.

## [0.3.0-rc.2] - 2026-12-12

### Added

- Check stable or preview releases in Settings, read release notes and save verified downloads. The CLI exposes the same checks through `akrion update check` and `akrion update download`.
- Inspect plugin versions, origins and dependencies. Update manually installed plugins from a local directory and roll back to the previous package.
- Run `akrion --headless commands` to discover commands. Send a JSON request over stdin and read replay events and terminal results as JSON lines.

## [0.3.0-rc.1] - 2026-12-12

### Added

- Switch between English, Simplified Chinese and the system language in **Settings → Language**. The workbench remembers the selection across restarts and preserves active recordings.
- Choose the Windows setup language before installation. The installer preselects the system language and remembers the choice for uninstall.
- Connect a serial device or start a demo, inspect live waveforms, then record and replay the session.
- Windows x64 downloads include a per-user installer, a machine-wide MSI and a portable ZIP. All three include the workbench and the `akrion.exe` CLI.
- Linux x86-64 downloads include an AppImage, portable tarball, DEB and RPM.
- Install, disable or remove local plugins from the workbench or CLI. Use `--safe` to open the host for recovery. Changes take effect after a restart.
- Choose a light, dark or system theme and keep sidebar sizes and panel selections between launches.

### Changed

- Native plugins now require API 2. Rebuild third-party plugins with the matching Qt and compiler kit. Installed bundled plugins update on startup. Disabled plugins stay disabled, and removed plugins stay removed. Existing run directories and `.akrion` archives remain readable.
- `akrion doctor --json` reports the application version alongside the build ID and plugin status.
