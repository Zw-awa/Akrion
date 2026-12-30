# Akrion

[English](README.md) · [简体中文](README.zh-CN.md) · [Downloads](#download-and-install) · [Device protocol](docs/ndjson.md) · [Changelog](CHANGELOG.md)

Akrion is a desktop workbench for embedded development. Connect a board over serial, watch signals on a shared timeline, and record a session to replay a fault after the board is disconnected.

![Akrion showing a live waveform, four channels and the recording controls](docs/images/workbench-light.png)

## Download and install

Find versioned downloads in [GitHub Releases](https://github.com/Zw-awa/Akrion/releases). For a development build, open a successful [Windows run](https://github.com/Zw-awa/Akrion/actions/workflows/windows.yml), download `windows-x64` under **Artifacts**, and extract it. GitHub requires sign-in for Actions downloads.

| Windows x64 download | How to use it |
| --- | --- |
| `Akrion-…-windows-x64-setup.exe` | Run the installer, then open **Akrion** from Start. It installs for your account under `%LOCALAPPDATA%\Programs\Akrion`. |
| `Akrion-…-windows-x64.zip` | Extract the entire ZIP and launch `akrion-gui.exe`. Keep the `bundled` and `qml` folders alongside the executables. |

Both downloads include the Qt runtime, the command-line tool and five plugins for serial input, NDJSON decoding, waveforms, recording and algorithm demos.

## Get started

The workbench uses Chinese labels. Try the built-in signal generator to make a recording without connecting hardware.

1. Open **算法演示** (Algorithm demo) in the left sidebar and select **开始演示** (Start demo). Watch the channels appear on the right.
2. Open **记录与回放** (Record and replay), name the recording and select **开始记录** (Record).
3. Select **保存并停止** (Save and stop), then stop the demo. Select the saved session and choose **回放记录** (Replay).

For live data, open **串口采集** (Serial), select the port, baud rate and NDJSON decoder, then click **连接设备** (Connect). Send one [JSON frame](docs/ndjson.md) per line using 8N1.

<details>
<summary>Dark theme</summary>

![Akrion workbench in dark mode](docs/images/workbench-dark.png)

</details>

## Command line

Run these commands in PowerShell from the folder containing `akrion.exe`. They check the installation, record a five-second demo and list saved sessions.

```powershell
.\akrion.exe doctor --json
.\akrion.exe demo --duration 5 --json
.\akrion.exe runs list --json
```

## Documentation and API

- **Device firmware** · [NDJSON guide](docs/ndjson.md) · [Frame schema](schemas/serial-frame.schema.json) · [C example](examples/serial_frame_example.c)
- **Native plugins** · [Plugin API](include/akrion/plugin.hpp) · [Example panel and decoder](examples/plugins/hello)
- **Algorithm components** · [C ABI](include/akrion/component.h) · [C++ interface](include/akrion/component.hpp) · [Rust SDK](sdk/rust/akrion-component)
- **Recordings** · [Run schema](schemas/run.schema.json) · [Summary schema](schemas/summary.schema.json)

## Platform support

Windows x64 builds use Qt 6.9.3 and MinGW 13.1. The desktop workbench and CLI share plugin settings and recording storage.

<details>
<summary>Build from source on Windows</summary>

Install Ninja, CMake 3.24+, Qt 6.5+ with Qt Quick, Quick Controls and SerialPort, and a matching MinGW kit. Use the [example configuration](.env.example) to set the Qt path in `.env` if needed. From the repository root, run the following commands in PowerShell.

```powershell
.\tools\qt.ps1 build -Ninja -AgentSafe
.\tools\qt.ps1 test -Ninja -AgentSafe
.\tools\qt.ps1 run -Ninja -AgentSafe
```

</details>

## Q&A

**Where are recordings and settings stored?**

Windows stores recordings in the roaming application data folder and plugin settings in local application data. Set `AKRION_STORE` and `AKRION_HOME` respectively to choose separate directories.

**How do I restore the built-in tools?**

Select **插件 → 恢复默认组合** (Plugins → Restore defaults), then restart Akrion. For startup problems, run `.\akrion-gui.exe --safe` to open plugin management.

**How do I install a plugin?**

Select **插件 → 安装本地插件** (Install local plugin), choose the folder containing `plugin.json`, and restart. Native plugins run in the host process. Use trusted API 2 packages built with the Qt and compiler kit shown by `doctor --json`.

## License

[Apache-2.0](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
