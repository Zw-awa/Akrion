# Akrion

[English](README.md) | 简体中文 · [Apache-2.0](LICENSE)

Akrion 希望成为一款默认简单好用、可以按需要自由装配的嵌入式开发工具。波形显示、协议解析、算法实验等能力由插件提供。官方发行版预装常用插件，让用户下载后即可开始使用；用户也可以移除全部功能插件，仅保留宿主，再安装适合自己的能力。

## 为什么做它

自己踩过的坑，希望后来的人不用再踩一遍。Akrion 希望把开发中反复需要的工具做好、公开，并让使用者保留选择权。正确、流畅、容易理解优先；代码尽量简洁，但不把内部省掉的工作转嫁给用户。

## 默认好用，也允许成为空壳

默认组合包含串口接入、NDJSON 协议解析、波形、实验记录与回放、算法演示。第一次启动自动安装这套组合，不需要先学习插件系统。

这些都是使用公开 SDK 的普通原生插件，可以分别停用或卸载。全部移除以后，程序仍提供窗口、插件管理和诊断入口。它不会偷偷恢复已卸载的插件。高级实验对比、算法版本追踪、AI 分析属于未来可选扩展，不是使用基础工具的前提。

## 当前实现

0.3 开发版本已将 GUI 与 CLI 改为同一插件宿主，官方功能通过本地插件包装配。安装、卸载、启停在重启后生效。第一版使用与宿主匹配的 Qt/C++ 工具链，不提供在线商店、脚本运行时或热卸载。

工作台以波形为中心，左侧每次显示一个工具，右侧通道栏可以收起。启动后等待连接，不自动运行演示。侧栏宽度、显隐和面板选择会保存；设置中可以即时选择浅色（首次默认）、深色或跟随系统，也可以重置布局。切换工具、收起面板和切换主题不会停止采集或录制。`Ctrl+B` 切换工具栏，`Ctrl+,` 打开设置。

![浅色工作台](docs/images/workbench-light.png)
![深色工作台](docs/images/workbench-dark.png)

现有的波形缓冲、缩放、游标、通道分组和按实际数据发现通道的行为保留。记录继续使用原始字节和结构化数据；已有运行目录与 `.akrion` 包保持可读。支持分隔条调整和主面板标签切换，不提供自由停靠或浮动窗口。

**插件 API 已升级为 2：** 新面板描述取代旧面板注册调用，旧原生插件需要重新编译，加载前会明确提示不兼容。已有用户可主动在插件管理中选择“恢复默认组合”，再重启，安装匹配的官方插件。程序不会自动恢复已卸载插件。主题与布局保存于 `AKRION_HOME/appearance.json`；卸载插件保留它的布局偏好。

## 快速开始

窗口顶部现在由 Akrion 自己绘制，与浅深主题保持一致。拖动顶部空白区域可移动窗口，双击可最大化／还原，边角可调整大小；右上角提供最小化、最大化／还原和关闭。Windows 顶部右键保留系统窗口菜单。

需要 Qt 6.5+ 的 Core、Gui、Qml、Quick、QuickControls2、SerialPort，以及配套 CMake/编译器。Windows 使用仓库脚本自动发现 Qt，必要时参考 `.env.example` 配置。

```powershell
.\tools\qt.ps1 build
.\tools\qt.ps1 test
.\tools\qt.ps1 smoke
.\tools\qt.ps1 run
```

命令行与 GUI 使用相同插件配置。波形插件在 CLI 下不创建面板。

```powershell
.\tools\qt.ps1 cli doctor --json
.\tools\qt.ps1 cli plugins list
.\tools\qt.ps1 cli init akrion.config.json
.\tools\qt.ps1 cli demo --config akrion.config.json --duration 10 --json
.\tools\qt.ps1 cli runs list --json
```

GUI 插件入口支持选择本地插件目录、启停、卸载和恢复默认组合。命令行等价操作：

```powershell
.\tools\qt.ps1 cli plugins install C:\path\to\trusted-plugin
.\tools\qt.ps1 cli plugins disable akrion.waveform
.\tools\qt.ps1 cli plugins uninstall akrion.algorithms
.\tools\qt.ps1 cli plugins restore
.\tools\qt.ps1 cli --safe plugins list
```

`--safe` 仅启动宿主。GUI 也可通过 `akrion-gui --safe` 恢复插件配置。若移除影响必需依赖，先显示依赖者；确认后使用 `--cascade` 一并停用。卸载保留设置和实验数据。已加载的包不会在运行中删除，包缓存也不会被再次自动加载。

`AKRION_HOME` 指定插件配置、包和设置目录；`AKRION_STORE` 指定实验数据目录；`AKRION_BUNDLES` 可覆盖官方默认包来源。插件包包含 `plugin.json`、原生库和可选的界面资源。只安装可信插件：原生插件与宿主同进程，无法隔离恶意代码或原生崩溃。

默认协议示例与设备接入说明见 [NDJSON 插件说明](docs/ndjson.md)。宿主不要求所有设备使用该协议；替代解析器可通过公开 SDK 接入。

## 架构与后续工作

- [架构和生命周期](docs/architecture.md)
- [重构里程碑与验证记录](docs/refactor-plan.md)
- [第三方插件 SDK 与独立示例](docs/plugin-sdk.md)
- [界面改版验收、截图与性能](docs/ui-validation.md)
- [上一轮插件重构的性能记录](docs/validation.md)

这些公开文档取代与其冲突的旧内部设计，不发布 `docs/private`。后续优先完善真实设备验证、插件开发体验和默认工作流；插件市场、脚本扩展、复杂实验流程仍是后续方向。
