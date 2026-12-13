# Akrion

[English](README.md) | [简体中文](README.zh-CN.md) · [Apache-2.0](LICENSE)

Akrion is an embedded development workbench for connecting to devices, viewing live data, and keeping a record of experiments. The default setup brings serial acquisition, waveform inspection, recording and replay together in one desktop application.

## What you can do with Akrion

- Connect to a device over a serial port and inspect incoming data as waveforms.
- Record and replay experiments, then revisit the data later.
- Use the included algorithm demonstrations and NDJSON device protocol, or assemble a different set of capabilities with plugins.
- Keep the tools you use and remove the ones you do not. The application can still start as an empty host, and removed plugins are not silently restored.
- Open existing run directories and `.akrion` archives created by supported versions.

Akrion is useful when you need a practical desktop companion for embedded development: bring up a board, check its output, capture a session, and inspect it again without building a separate tool for every experiment.

## The workbench

The waveform is the main workspace, with device tools in a sidebar and channel information alongside the plot. Light, dark and system themes are available. The interface remembers panel and layout choices. Switching panels or themes does not stop an active capture.

![Akrion light workbench](docs/images/workbench-light.png)

![Akrion dark workbench](docs/images/workbench-dark.png)

## Quick start

Akrion uses Qt 6.5 or newer with CMake and a compatible C++ toolchain. On Windows, the repository helper can discover a Qt MinGW installation; see `.env.example` if it needs configuration.

```powershell
.\tools\qt.ps1 build
.\tools\qt.ps1 run
```

To run the checks or use the command-line tools:

```powershell
.\tools\qt.ps1 test
.\tools\qt.ps1 cli doctor --json
.\tools\qt.ps1 cli plugins list
.\tools\qt.ps1 cli runs list --json
```

The GUI also provides plugin management. Changes to installed or enabled plugins take effect after restarting Akrion. Native plugins run in the application process; install only plugins you trust.

## Device data

The included NDJSON decoder accepts newline-terminated JSON frames. See the [NDJSON format and example](docs/ndjson.md). Other decoders can support different device formats.

## License

Akrion is licensed under Apache License 2.0. See [LICENSE](LICENSE).
