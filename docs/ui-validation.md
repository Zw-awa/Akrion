# Workbench / API 2 validation — 2026-11-30

Environment: Windows x64, Qt 6.9.3, MinGW GCC 13.1.0, Release. The existing working source was backed up before editing; private documents, experiment data and existing plugin profiles were not changed. This report follows the [previous plugin refactor](validation.md), whose measurements remain historical rather than claims about this UI revision.

## Delivered behavior

- Default light, dark and follow-system themes, saved in `AKRION_HOME/appearance.json`. Controls, plots, cursor/event markers, dialogs, dropdowns and scrollbars share the theme. Plot channel colors remain user/data choices.
- Tool rail, one visible tool, retained panel instances, main tabs, resizable tool/channel sidebars, stable saved selections and a layout reset. Default widths are 272 / 224 logical pixels; the channel inspector becomes a drawer when plot space is narrow.
- Startup waits for data. Default plugins, an empty host and the separately compiled example all work. Empty host has no serial, waveform or algorithm page.
- API 2 panel descriptors; official plugins and standalone example updated. API 1 packages fail validation before native loading. Existing users explicitly restore the official bundle or rebuild third-party plugins, then restart. No experiment-format migration.

## Automated and native-window checks

All **10 CTest suites** pass: the previous eight plus appearance and workbench tests. The black-box plugin suite contains 12 cases; five Python protocol/tooling tests also pass.

Coverage includes persistent themes/layout/reset and corrupt-file preservation; stable/duplicate/invalid panel identifiers; API 1 rejection; removing/reinstalling plugins while retaining layout; startup rollback and dependency cases; archive/export/replay compatibility; empty/default/independent/restored GUI profiles. A separately compiled example uses only the public SDK and Qt Core.

The workbench test starts a demo and recording, switches all theme modes, switches/hides tools, opens settings/plugin dialogs, queues an uninstall, resets layout, changes channel visibility, zooms and places a cursor. It asserts that the same controller and panel instances remain and acquisition/recording continue. The narrow drawer and Tab focus also run against the actual Windows display backend at 200% scale. Offscreen CTest remains a QML-loading and lifecycle regression check, not evidence of GPU rendering.

The Windows capture script completed **36 scenes** without QML warnings or failed image captures: 24 theme/size/scale combinations plus default-data, waiting, settings, plugins, records, narrow, empty and independent-plugin scenes. Native backend logging can include Qt's existing non-unit-line-width notice and Windows size-limit notices; these are recorded separately from QML errors. The screenshots in this directory are actual application captures, not mockups.

| Requested logical client size | 100% | 125% | 150% | 200% |
| --- | --- | --- | --- | --- |
| 1280 × 800 | 1280 × 800 | 1280 × 800 | 1280 × 759 | 1280 × 570 |
| 1920 × 1080 | 1920 × 1080 | 1920 × 911 | 1920 × 759 | 1920 × 570 |

Scaling uses `QT_SCALE_FACTOR=1/1.25/1.5/2` with `QT_FONT_DPI=96` and the Windows graphics backend; it does not change the user's Windows display setting. The available physical desktop limits high-DPI window height. Exact full-height 1920 × 1080 logical windows at every scale and cross-monitor DPI transitions are therefore **not fully verified**. Additional 640 × 400 logical / 1280 × 800 physical screenshots at 200% check scroll access, settings/plugin dialogs and the channel drawer. Inspect the recorded actual dimensions before interpreting the matrix as coverage of a particular display.

System mode follows the actual OS scheme (light on this test machine); persistence and the color-scheme signal path are tested. A manual OS light/dark toggle and screen-reader walkthrough remain useful checks. No physical serial device was connected: demo, recording, replay and export are exercised; hardware connect/disconnect, sustained saturation and long recordings still require a device.

## Performance

| Path | Frames/s | Peak working set (MiB) | Largest event-loop gap (ms), median of trials |
| --- | ---: | ---: | ---: |
| previous-direct | 97,607 | 31.17 | 19.80 |
| current-direct | 91,630 | 31.87 | 20.39 |
| previous-plugins | 42,086 | 32.90 | 26.74 |
| current-plugins | 43,175 | 33.64 | 25.69 |
| previous-gui | 31,244 | 148.69 | 172.88 |
| current-gui | 29,930 | 191.61 | 76.50 |

The new full GUI has about 4.2% lower median throughput and 42.9 MiB more peak working set in this run. Individual trials vary with CPU/GPU load; this is not a statistically established speedup or a latency guarantee. The largest single new-GUI event-loop gap was 90.69 ms. Duplicate hidden drawer controls were removed during review, but the remaining UI overhead is reported rather than claimed fixed.

The paired comparison uses the same 250,000 NDJSON frames / eight channels, 64 KiB chunks, fixed 120,000-frame display history and 1,000-pixel snapshots on a 16 ms timer, with three trials per case. The preserved previous executable provides the direct/plugin baselines. The previous full GUI is rebuilt in a disposable source copy with only the measurement harness added; old/new full GUIs use 1280 × 800 logical windows on the actual Windows backend. Their plot areas follow their respective layouts. Reading the file, pipeline work and painting are measured; hardware serial I/O and disk recording are not.

All trials consume 250,000 frames with zero sequence gaps and the same bounded display buffer. This distinguishes normal eviction of old display history from input loss. The complete GUI has additional rendering/UI costs and startup stalls; a high-throughput file replay is not a promise of smooth real-device operation at that rate. Native callbacks remain synchronous and can stall the event loop. The earlier JSON/plugin-dispatch overhead has **not** been solved by this visual redesign.

## Reproduction and local package

```powershell
.\tools\qt.ps1 build -AgentSafe
.\tools\qt.ps1 test -AgentSafe
python -m unittest discover -s tests -p 'test_*.py'
python tests/ui_capture.py build/qt-agent --matrix
python tests/benchmark.py build/qt-agent
python tests/ui_prepare_baseline.py C:/preserved/pre-ui-source build/ui-before-source
# Configure/build build/ui-before-source with the same Qt/toolchain into build/ui-before,
# targeting akrion-stream-benchmark.
python tests/ui_benchmark.py build/qt-agent --previous C:/preserved/plugin-build --previous-gui build/ui-before
.\tools\qt.ps1 deploy -AgentSafe
python tests/deployed_smoke.py dist/Akrion build/qt-agent/deployed-acceptance
```

Run rendering/benchmark scripts with the matching Qt/compiler bin directories on PATH. The deployment test removes those paths and Qt import/plugin overrides, uses an isolated profile and the bundled Windows backend, then checks light/dark GUI and CLI diagnostics. It deliberately does not request an unbundled offscreen platform.

The delivered local preview folder is `dist/Akrion-workbench-preview-20261130`. `Start-Akrion.cmd` uses a separate `.preview-profile` under that folder so existing API 1 plugin settings are not rewritten; normal experiment storage remains unchanged. Directly launching `akrion-gui.exe` uses the normal profile and may require explicit **Restore defaults** after the API change. Neither approach automatically reinstalls user-removed plugins. No commit was created during the workbench revision. The subsequent custom-titlebar changes and first documentation commit are described in [window-frame-validation.md](window-frame-validation.md).
