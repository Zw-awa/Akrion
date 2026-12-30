# Editing Akrion

## Shared behavior

- Implement plugin activation, state transitions and update checks in `src/host`. Exercise both `src/cli/main.cpp` and `src/main.cpp` when changing shared behavior. The CLI runs under `QCoreApplication` with no display server.
- Keep native plugin transitions restart-safe. Test an existing profile with a disabled plugin, a removed bundled plugin and a manual installation. Check the next two starts for unintended reinstalls or repeated migrations.
- For public plugin header changes, build `examples/plugins/hello` against the installed SDK. Check the API version gate before changing binary interfaces.
- Preserve the [CLI contract](docs/cli.md) across human, JSON and headless output. Check stdout for one terminal result after all events, including on errors.
- Keep serial framing, recording readers and writers aligned with `schemas/`, [device examples](docs/ndjson.md) and existing recordings. Validate and replay an older run when changing storage.

## Workbench changes

- Reuse `qml/Akrion/Ui` controls. Persist stable IDs in `appearance.json`. Preserve unknown fields and verify loading an old profile without rewriting it on startup.
- Follow the [translation guide](i18n/README.md) for visible strings. Exercise language and theme changes during recording in `tests/workbench_tests.cpp` and check both languages in the deployed application.

## Verification

- Set `AKRION_HOME` and `AKRION_STORE` to separate temporary directories for manual checks. Use copies of existing data for migrations. See `tests/plugin_integration.py` for isolated process tests.
- Use the [platform build and test commands](.github/RELEASING.md#rehearse-locally) from the repository root. Run the affected CTest targets while iterating and the full suite before packaging. Report simulated acquisition separately from physical serial tests.
- For package or version changes, follow [release verification](.github/RELEASING.md). Check that the compiled versions, changelog section and generated package names agree.
