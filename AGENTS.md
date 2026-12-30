# Working in Akrion

Akrion is a Qt 6 and C++20 workbench for serial acquisition, live waveforms and recording. Run commands from the repository root.

## Map

- `src/cli/main.cpp` runs a `QCoreApplication`. `src/main.cpp` hosts Qt Quick. Both use `src/host/runtime.cpp` for plugin state, command registration and activation.
- `include/akrion/plugin.hpp` defines the native plugin contract. `examples/plugins/hello` builds against the public SDK as an independent project.
- `src/plugins/records/commands.cpp` implements capture, validation, export, replay and run archives. `schemas/` and `docs/ndjson.md` describe the wire and storage formats.
- `qml/Shell.qml` composes the workbench. Reuse `qml/Akrion/Ui` controls. Keep persisted IDs independent of translated labels. Follow [the translation guide](i18n/README.md) for UI changes.
- `tools/release.py` checks compiled versions and release notes. See [release verification](.github/RELEASING.md) for native packaging.

## Build and verify

On Windows use PowerShell with Qt 6.9.3, MinGW 13.1, Ninja and CMake. Set `QT_ROOT` for a nonstandard Qt installation.

```powershell
./tools/qt.ps1 build -Ninja -AgentSafe
./tools/qt.ps1 test -Ninja -AgentSafe
python -m unittest discover -s tests -p 'test_*.py'
```

On Linux point `QT_ROOT` at the Qt `gcc_64` directory.

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build build/linux --parallel 4
ctest --test-dir build/linux --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py'
```

## Run unattended

Use a temporary directory for `AKRION_HOME` (profile) and a separate `AKRION_STORE` (recordings). `tests/plugin_integration.py` demonstrates isolated runs. Use the `akrion` CLI from a built kit or an extracted package. Discover enabled commands with `akrion --headless commands` and follow [the automation contract](docs/cli.md).

For a hardware-free check, run `demo --duration 0.1`, read `data.run_id` from the terminal result, then run `validate` and `replay` with that ID. Report physical serial tests separately from demo runs. Test stored-data or plugin migrations against a copy of an older profile and verify a second startup.

Preserve the existing human CLI and machine formats when extending commands. Keep progress and frame events separate from the terminal result. Native plugin changes take effect on the next process start. Use `--safe` to inspect a profile when plugin startup fails.
