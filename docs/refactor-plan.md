# Akrion 0.3 refactoring milestones

## Intent and decisions

Provide a useful default bundle and a genuinely empty host. Official capabilities use the same SDK as independent extensions. Local native packages only; activation changes take effect on restart. Directly replace the previous monolithic runtime; keep experiment data, not internal API compatibility. No online store, scripting engine, live unload, or AI analysis in this release.

## Milestones

1. Preserve working changes and existing data contracts; rewrite both READMEs and public architecture documents.
2. Implement package discovery, validation, dependency ordering, owner-scoped lifecycle, settings and empty-host recovery.
3. Move serial, NDJSON, waveform, records/replay and algorithms into official packages. Use a shared stream path from GUI/CLI sources to subscribers. Remove the fixed AppController assembly.
4. Package defaults and provide a separately built third-party sample. Validate empty host, restoration, failures, retained data, and processing limits.

## Verification

The five existing test binaries passed before refactoring. Rebuild and rerun their source tests after changes. Additional integration tests exercise plugin packages, dependency failures, safe mode, independent installation, uninstall/restart, command availability and old-format run round trips. GUI smoke checks load every official panel and the empty shell. Measurement uses the same synthetic input and waveform workload before/after; hardware serial behaviour still needs a physical device.

Validation reports for the plugin refactor and API 2 workbench will be committed with the delivery documentation. Until then, this roadmap defines the checks to perform rather than certifying their results. Do not interpret static limits as measured real-device throughput guarantees.

## Follow-up

The API 2 workbench adds shared themes, stable panel descriptors, retained split/tab layouts and compact official panels. Real-device soak tests, richer channel metadata editing and measured worker-thread isolation come before a plugin marketplace. Advanced comparisons, algorithm provenance and AI suggestions remain opt-in extensions. Future work must retain the empty-host acceptance case.
