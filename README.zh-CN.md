# Akrion

[English](README.md) | [简体中文](README.zh-CN.md) · [Apache-2.0](LICENSE)

Akrion 是一款面向嵌入式开发的桌面工作台，用于连接设备、查看实时数据和保存实验记录。默认安装组合了串口采集、波形查看、记录与回放，打开应用即可开始使用。

## Akrion 能帮你做什么

- 通过串口连接设备，并将收到的数据以波形显示。
- 记录和回放实验，之后可以重新查看采集数据。
- 使用内置的算法演示和 NDJSON 设备协议，也可以通过插件更换或组合所需能力。
- 保留常用工具，移除不需要的插件。移除全部功能插件后，应用仍可作为空宿主启动，也不会擅自恢复已移除的插件。
- 打开受支持版本生成的运行目录和 `.akrion` 实验包。

当你需要一款嵌入式开发桌面工具时，Akrion 可以用于板卡联调、检查输出、保存采集过程并在之后复看数据，减少为每次实验单独搭建工具的麻烦。

## 工作台

波形是主要工作区，设备工具位于侧栏，通道信息显示在波形旁。应用提供浅色、深色和跟随系统主题，并记住面板和布局选择。切换面板或主题不会中断正在进行的采集。

![Akrion 浅色工作台](docs/images/workbench-light.png)

![Akrion 深色工作台](docs/images/workbench-dark.png)

## 快速开始

Akrion 需要 Qt 6.5 或更新版本、CMake 和兼容的 C++ 工具链。Windows 下仓库脚本可以自动查找 Qt MinGW；如需指定路径，请参考 `.env.example`。

```powershell
.\tools\qt.ps1 build
.\tools\qt.ps1 run
```

运行检查或使用命令行工具：

```powershell
.\tools\qt.ps1 test
.\tools\qt.ps1 cli doctor --json
.\tools\qt.ps1 cli plugins list
.\tools\qt.ps1 cli runs list --json
```

也可以在图形界面中管理插件。插件安装、启停或卸载后，重启 Akrion 即可应用变更。原生插件与应用运行在同一进程中，请只安装信任的插件。

## 设备数据

内置 NDJSON 解码器读取以换行符结束的 JSON 数据帧。格式和示例见 [NDJSON 说明](docs/ndjson.md)。其他解码器也可以支持不同的设备数据格式。

## 许可证

Akrion 使用 Apache License 2.0 许可证，详见 [LICENSE](LICENSE)。
