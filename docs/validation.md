# Akrion 0.3 local validation — 2026-11-29

Environment: Windows x64, Qt 6.9.3, MinGW GCC 13.1.0, Release. Tests use isolated plugin profiles and experiment directories. No device data or user plugin settings were used or deleted.

## Functional results

- All eight CTest suites passed: existing package/storage, decoder/core, algorithm components, C ABI and waveform tests; runtime lifecycle; GUI acquisition/record/replay; native-plugin black-box integration (11 cases).
- Five existing Python protocol/tooling tests passed.
- Default, empty, independent-example-only and restored-default GUI configurations load without QML warnings. The separately built example uses only public SDK headers and Qt Core, registers a panel/command and replaces NDJSON with a scalar decoder.
- GUI acquisition using sine/none/passthrough retains the original working change: exactly target, actual, noise and filtered channels are discovered; control/error channels are absent. Recording and replay retain these channels.
- Uninstall during acquisition changes only the next startup configuration. Concurrent stale configuration writes are rejected. Failed startup rolls registrations back; shutdown clears commands/panels. Dependency removal requires explicit cascade, and absent/cyclic dependencies leave independent plugins usable.
- Removing every official plugin twice across restarts leaves an empty host; defaults return only on explicit restore. Settings survive uninstall/reinstall. Recorded data remains readable after removing/reinstalling capabilities.
- Package identity/API checks, duplicate IDs, missing/cyclic dependencies, oversized input, corrupt configuration and intentional startup failure have explicit diagnostics.
- The original 0.2 executable and new CLI generated 50 frames from the same config and seed 42. All numeric values, device timestamps, sequence numbers and algorithm counters matched. The new CLI validated, exported, archived, unpacked and replayed both versions' runs. Host receipt times are intentionally excluded from equality.
- The deployment helper produced a standalone Windows bundle. CLI diagnostics and GUI smoke passed with installed Qt/compiler paths removed from PATH and Qt import/plugin overrides cleared. The package includes the Windows display backend. An initial test incorrectly requested the unbundled offscreen backend and failed; using the actual Windows backend passed.

## Measured processing overhead

`tests/benchmark.py` generates the same 250,000 frames with eight channels for both paths. Both read 64 KiB chunks, retain at most 120,000 display frames, and calculate 1,000-pixel waveform snapshots on a 16 ms event-loop timer. Three trials per path; medians below.

The direct baseline uses the existing, unchanged decoder and waveform implementation linked directly. The plugin path loads the actual NDJSON and waveform plugins through the runtime. This compares the old direct processing path with plugin dispatch; it is not a measurement of the entire old GUI executable, GPU rendering, disk recording or physical serial throughput.

| Measurement | Direct baseline | Plugin path |
| --- | ---: | ---: |
| Input frames processed | 250,000 | 250,000 |
| Sequence gaps | 0 | 0 |
| Final display buffer | 120,000 | 120,000 |
| Processing duration | 1.963 s | 6.263 s |
| Throughput | 127,332 frames/s | 39,914 frames/s |
| Peak working set | 31.11 MiB | 32.73 MiB |
| Largest event-loop gap, median of trials | 19.04 ms | 25.82 ms |

The largest single plugin-path event-loop gap was 39.86 ms. Display history older than its fixed window is evicted by design; that is distinct from acquisition loss. Recording uses synchronous sinks and receives complete input instead of the display buffer. Its raw/frame/archive round trips are tested separately.

The JSON envelope conversion and dispatch path currently takes about 3.19 times as long as the direct path. This is a measured regression, not a performance-neutral refactor. Avoid redundant frame conversions and evaluate a typed/batched SDK before targeting high-rate acquisition. The tests found no input loss or unbounded frame queue in this workload, but do not establish a long-running memory-leak guarantee.

## Reproduction and remaining validation

Build with `tools/qt.ps1 build`, then run `tools/qt.ps1 test` and `python -m unittest discover -s tests -p 'test_*.py'`. With the matching Qt and compiler directories on PATH:

```powershell
python tests/benchmark.py build/qt-agent
python tests/legacy_compatibility.py C:/path/to/original/akrion.exe build/qt-agent
.\tools\qt.ps1 deploy -AgentSafe
```

Use the actual build directory (`build/qt-agent` or `build/qt-local`). Benchmark JSON and GUI screenshots are generated under the build directory, not committed. The legacy comparison requires an independently preserved old executable. The original working files were preserved before replacing the monolithic controller; their channel-discovery behaviour has explicit coverage above.

Physical serial hardware, sustained device/OS buffer saturation, long-duration recording, and other Qt/compiler/platform combinations still require testing. There is one active stream and synchronous processing in this version; slow third-party callbacks can delay the UI. Native plugins remain trusted in-process code. No marketplace, script runtime, hot unloading or crash isolation is claimed.
