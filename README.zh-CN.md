# Akrion

[English](README.md) · [简体中文](README.zh-CN.md) · [下载安装](#下载安装) · [设备协议](docs/ndjson.md) · [更新日志](CHANGELOG.md)

Akrion 是一款嵌入式开发工作台。通过串口连接开发板，在同一条时间轴上观察多路信号，录下调试过程。即使开发板已经断开，也能回放故障发生时的波形。

![Akrion 工作台中的实时波形、四个通道和录制工具](docs/images/workbench-light.png)

## 下载安装

版本发布包见 [GitHub Releases](https://github.com/Zw-awa/Akrion/releases)。体验开发版时，登录 GitHub，打开一次成功的 [桌面构建](https://github.com/Zw-awa/Akrion/actions/workflows/windows.yml)，在 **Artifacts** 下下载 `windows-x64` 或 `linux-x64` 并解压。

| Windows x64 下载文件 | 使用方式 |
| --- | --- |
| `Akrion-…-windows-x64-setup.exe` | 双击运行，选择简体中文或英语完成安装，通过开始菜单打开 **Akrion**。默认安装到当前用户的 `%LOCALAPPDATA%\Programs\Akrion`。 |
| `Akrion-…-windows-x64.msi` | 为所有用户安装到 `Program Files`。管理员可使用 `msiexec /i Akrion-v0.3.0-rc.3-windows-x64.msi /qn` 静默部署。 |
| `Akrion-…-windows-x64.zip` | 完整解压，双击 `akrion-gui.exe`。请将 `bundled`、`qml` 等目录与程序放在一起。 |

| Linux x86-64 下载文件 | 使用方式 |
| --- | --- |
| `.AppImage` | 执行 `chmod +x Akrion-*.AppImage`，再运行 `./Akrion-*.AppImage`。添加 `--cli doctor --json` 可检查安装状态。 |
| `.tar.gz` | 解压后进入程序目录，运行 `./akrion-gui`。 |
| `.deb` | 在 Ubuntu 24.04 上运行 `sudo apt install ./Akrion-*.deb`。 |
| `.rpm` | 在系统库兼容的 RPM 桌面环境中运行 `sudo dnf install ./Akrion-*.rpm`。 |

所有版本都包含 Qt 运行库、命令行工具，以及串口采集、NDJSON 解码、波形、记录与回放、算法演示五个插件。

## 快速开始

工作台默认跟随系统语言。按 **Ctrl+,** 打开 **设置 → 通用 → 语言**，可以选择 **跟随系统**、**简体中文** 或 **English**。切换即时生效，录制期间也可以更改。

用内置信号源就能完成第一次录制。

1. 在左侧选择 **算法演示**，点击 **开始演示**。右侧会列出当前信号的通道和数值。
2. 打开 **记录与回放**，填写记录名称，点击 **开始记录**。
3. 点击 **保存并停止**，再停止演示。选中刚才保存的记录，点击 **回放记录**。

连接开发板时，打开 **串口采集**，选择串口、波特率和 NDJSON 解码器，点击 **连接设备**。设备端使用 8N1 串口格式，每行发送一帧 [JSON 数据](docs/ndjson.md)。

<details>
<summary>查看深色主题</summary>

![Akrion 深色工作台](docs/images/workbench-dark.png)

</details>

## 命令行

在 `akrion.exe` 所在目录打开 PowerShell，依次检查安装状态、录制 5 秒演示信号、列出已保存的记录。

```powershell
.\akrion.exe doctor --json
.\akrion.exe demo --duration 5 --json
.\akrion.exe runs list --json
```

### 无界面自动化

运行 `akrion --headless commands` 查看当前可用的命令。脚本和 AI 代理可以通过 `--headless --stdin` 传入一行 JSON，按行读取事件和最终结果。完整 Python 示例见 [CLI 指南](docs/cli.md)。

```sh
akrion --headless demo --duration 0.5 --seed 42
akrion --headless plugins info akrion.records
akrion update check --channel preview
```

## 文档与 API

- **设备接入** · [NDJSON 协议](docs/ndjson.md) · [数据帧结构](schemas/serial-frame.schema.json) · [C 语言发送示例](examples/serial_frame_example.c)
- **原生插件** · [插件 API](include/akrion/plugin.hpp) · [面板与解码器示例](examples/plugins/hello)
- **算法组件** · [C ABI](include/akrion/component.h) · [C++ 接口](include/akrion/component.hpp) · [Rust SDK](sdk/rust/akrion-component)
- **实验记录** · [运行记录结构](schemas/run.schema.json) · [统计摘要结构](schemas/summary.schema.json)

## 平台支持

持续集成使用 Qt 6.9.3，在 Windows x64 上使用 MinGW 13.1，在 Ubuntu 24.04 x86-64 上使用 GCC。Linux 版本需要 glibc 2.39 或更新版本。桌面应用与命令行工具共享插件设置和实验记录。

<details>
<summary>在 Windows 上从源码构建</summary>

安装 Ninja、CMake 3.24 或更新版本、Qt 6.5 或更新版本和配套的 MinGW 工具链。Qt 组件需要包含 Qt Quick、Quick Controls、Network、SerialPort 和 Linguist Tools。如需指定 Qt 路径，请参考 [环境配置示例](.env.example)。在项目根目录打开 PowerShell 并执行以下命令。

```powershell
.\tools\qt.ps1 build -Ninja -AgentSafe
.\tools\qt.ps1 test -Ninja -AgentSafe
.\tools\qt.ps1 run -Ninja -AgentSafe
```

</details>

## 常见问题

**如何更新应用和手动安装的插件？**

打开 **设置 → 应用更新**，选择 **稳定版** 或 **包含预发布版**，点击 **检查更新**。选择文件格式并下载，校验通过后可打开下载目录进行安装。手动安装的插件可在 **插件 → 从目录更新** 中选择新版目录，重启后生效。选择 **回退版本** 可恢复上一个插件包。

**记录和设置存在哪里？**

在 **设置 → 数据** 中点击 **打开目录**，可以查看当前配置目录。点击 **立即备份**，将语言、主题、更新通道和工作区布局保存到 `appearance.backup.json`。每个配置目录保留一份备份，点击 **恢复备份** 后立即生效。插件设置和实验记录单独保存。

Windows 默认将实验记录保存在用户的漫游应用数据目录，将插件和设置保存在本地应用数据目录。可分别通过环境变量 `AKRION_STORE` 和 `AKRION_HOME` 指定位置。

**升级后，已安装的插件会怎样？**

启动时，Akrion 会自动更新已安装的内置插件，保留插件设置和禁用状态。已卸载的工具继续保持卸载，手动安装的插件独立管理。如需恢复缺失的工具，请打开 **插件 → 恢复默认组合**，然后重启 Akrion。遇到启动问题时，可以运行 `.\akrion-gui.exe --safe` 进入插件管理界面。

**如何安装插件？**

点击 **插件 → 安装本地插件**，选择包含 `plugin.json` 的文件夹并重启。原生插件在应用进程中运行，请选择来源可信、与 `doctor --json` 显示的 Qt 和编译器版本匹配的 API 2 插件。

## 许可证

[Apache-2.0](LICENSE) · [第三方软件声明](THIRD_PARTY_NOTICES.md)
