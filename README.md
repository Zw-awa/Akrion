# Akrion

[English](README.md) · [简体中文](README.zh-CN.md) · [Downloads](#download-and-install) · [Device protocol](docs/ndjson.md) · [Changelog](CHANGELOG.md)

Akrion is a desktop workbench for embedded development. Connect a board over serial, watch signals on a shared timeline, and record a session to replay a fault after the board is disconnected.

![Akrion showing a live waveform, four channels and the recording controls](docs/images/workbench-light-en.png)

## Download and install

Find versioned downloads in [GitHub Releases](https://github.com/Zw-awa/Akrion/releases). For a development build, open a successful [desktop build](https://github.com/Zw-awa/Akrion/actions/workflows/windows.yml), download `windows-x64` or `linux-x64` under **Artifacts**, and extract it. GitHub requires sign-in for Actions downloads.

| Windows x64 download | How to use it |
| --- | --- |
| `Akrion-…-windows-x64-setup.exe` | Choose English or Simplified Chinese in the installer, then open **Akrion** from Start. It installs for your account under `%LOCALAPPDATA%\Programs\Akrion`. |
| `Akrion-…-windows-x64.msi` | Install for all users in `Program Files`. Administrators can deploy with `msiexec /i Akrion-v0.3.0-rc.3-windows-x64.msi /qn`. |
| `Akrion-…-windows-x64.zip` | Extract the entire ZIP and launch `akrion-gui.exe`. Keep the `bundled` and `qml` folders alongside the executables. |

| Linux x86-64 download | How to use it |
| --- | --- |
| `.AppImage` | Run `chmod +x Akrion-*.AppImage` and launch `./Akrion-*.AppImage`. Add `--cli doctor --json` to check the installation. |
| `.tar.gz` | Extract the archive and launch `./akrion-gui` from the extracted directory. |
| `.deb` | Run `sudo apt install ./Akrion-*.deb` on Ubuntu 24.04. |
| `.rpm` | Run `sudo dnf install ./Akrion-*.rpm` on an RPM desktop with compatible system libraries. |

All downloads include the Qt runtime, the command-line tool and five plugins for serial input, NDJSON decoding, waveforms, recording and algorithm demos.

## Get started

The workbench follows the system language. Press **Ctrl+,** and choose **Settings → General → Language** to switch between **Follow system**, **简体中文** and **English**. The change takes effect immediately, including during recording.

Try the built-in signal generator to make a recording without connecting hardware.

1. Open **Algorithm demo** in the left sidebar and select **Start demo**. Watch the channels appear on the right.
2. Open **Record and replay**, name the recording and select **Start recording**.
3. Select **Save and stop**, then stop the demo. Select the saved session and choose **Replay**.

For live data, open **Serial capture**, select the port, baud rate and NDJSON decoder, then click **Connect device**. Send one [JSON frame](docs/ndjson.md) per line using 8N1.

<details>
<summary>Dark theme</summary>

![Akrion workbench in dark mode](docs/images/workbench-dark-en.png)

</details>

## Command line

Run these commands in PowerShell from the folder containing `akrion.exe`. They check the installation, record a five-second demo and list saved sessions.

```powershell
.\akrion.exe doctor --json
.\akrion.exe demo --duration 5 --json
.\akrion.exe runs list --json
```

### Headless automation

Use `akrion --headless commands` to discover the active command set. For scripts and agents, `--headless --stdin` accepts one JSON line and emits structured events followed by a terminal result. See the [CLI guide](docs/cli.md) for a complete Python example.

```sh
akrion --headless demo --duration 0.5 --seed 42
akrion --headless plugins info akrion.records
akrion update check --channel preview
```

## Documentation and API

- **Device firmware** · [NDJSON guide](docs/ndjson.md) · [Frame schema](schemas/serial-frame.schema.json) · [C example](examples/serial_frame_example.c)
- **Native plugins** · [Plugin API](include/akrion/plugin.hpp) · [Example panel and decoder](examples/plugins/hello)
- **Algorithm components** · [C ABI](include/akrion/component.h) · [C++ interface](include/akrion/component.hpp) · [Rust SDK](sdk/rust/akrion-component)
- **Recordings** · [Run schema](schemas/run.schema.json) · [Summary schema](schemas/summary.schema.json)

## Platform support

CI builds and tests Qt 6.9.3 on Windows x64 with MinGW 13.1 and Ubuntu 24.04 x86-64 with GCC. Linux packages target glibc 2.39 or newer. The desktop workbench and CLI share plugin settings and recording storage.

<details>
<summary>Build from source on Windows</summary>

Install Ninja, CMake 3.24+, Qt 6.5+ with Qt Quick, Quick Controls, Network, SerialPort and Linguist Tools, and a matching MinGW kit. Use the [example configuration](.env.example) to set the Qt path in `.env` if needed. From the repository root, run the following commands in PowerShell.

```powershell
.\tools\qt.ps1 build -Ninja -AgentSafe
.\tools\qt.ps1 test -Ninja -AgentSafe
.\tools\qt.ps1 run -Ninja -AgentSafe
```

</details>

## Q&A

**How do I update Akrion or a local plugin?**

In **Settings → Updates**, select **Stable** or **Include previews**, then **Check for updates**. Choose a package and select **Download**. Open the download folder to install the verified file. For a manually installed plugin, choose **Plugins → Update from folder** and restart. **Roll back** restores the previous package.

**Where are recordings and settings stored?**

Use **Settings → Data → Open folder** to open the current profile. **Back up now** saves the language, theme, update channel and workspace layout to `appearance.backup.json`. Each profile keeps one backup. **Restore backup** applies it immediately. Plugin settings and recordings live separately.

Windows stores recordings in the roaming application data folder and plugin settings in local application data. Set `AKRION_STORE` and `AKRION_HOME` respectively to choose separate directories.

**What happens to plugins during an upgrade?**

Akrion refreshes installed bundled plugins on startup and keeps your settings, disabled tools and removals. Manually installed plugins stay separate. To recover missing tools, select **Plugins → Restore defaults**, then restart Akrion. For startup problems, run `.\akrion-gui.exe --safe` to open plugin management.

**How do I install a plugin?**

Select **Plugins → Install local plugin**, choose the folder containing `plugin.json`, and restart. Native plugins run in the host process. Use trusted API 2 packages built with the Qt and compiler kit shown by `doctor --json`.

## License

[Apache-2.0](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
