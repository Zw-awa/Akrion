# Native plugin SDK

Implement `akrion::sdk::Plugin` from `include/akrion/plugin.hpp` in a QObject with `Q_INTERFACES` and `Q_PLUGIN_METADATA`. Register capabilities in `start(Host&, QString*)`; stop work and destroy owned objects in `stop()`. Do not keep source/decoder instances alive past plugin shutdown. APIs are application-thread only; callbacks must finish promptly. Do not recursively start or stop streams from a stream callback.

The host automatically removes all owner registrations. An external plugin has exactly the same interfaces as official plugins: source/decoder factories, raw/frame/event subscriptions, services, commands, settings and QML panels. Registration names must be unique; false indicates a conflict. Check registration results and fail startup rather than silently omitting a feature.

## Independent build

`examples/plugins/hello` is a separate CMake project that uses only the public SDK and Qt Core. Configure it with the same Qt/toolchain/build mode as the host and `-DAKRION_SDK=<Akrion checkout>/include`. Its output directory is a directly installable package. The example registers a `hello` command and a one-column text decoder (`example.scalar`); the decoder can replace NDJSON for a compatible device without changing the host.

Copy a matching official `plugin.json` as a reference for the platform/build fields, or use the provided CMake generation. Package `requires` entries are plugin IDs; dependencies must be installed and enabled. First-version dependencies use the exact host compatibility boundary, without semantic-version range negotiation. A duplicate installed ID is rejected; uninstall then install to replace a package. Settings survive replacement.

## Panels and data

From a Qt MinGW developer terminal at the repository root, replace the kit path below with the same Qt kit used to build the host:

```powershell
cmake -S examples/plugins/hello -B build/hello -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DAKRION_SDK="$PWD/include" -DCMAKE_PREFIX_PATH="C:/Qt/6.9.3/mingw_64"
cmake --build build/hello
.\tools\qt.ps1 cli plugins install "$PWD/build/hello/package"
.\tools\qt.ps1 cli hello
```

The example supplies an independent QML panel as well as its command and decoder. An external project can use the installed SDK's `include/` directory instead of the checkout. Match the actual kit/compiler and build mode printed by `akrion doctor`.

A panel is a local QML URL and a QObject controller. Its root requires `property var controller` and defines `implicitHeight`. It is constructed only in the GUI. Use `Host::gui()` before registering a panel. A plugin may contain only a panel or command and work in an otherwise empty host.

API **2**, IID `org.akrion.Plugin/2.0`, replaces the old positional panel call:

```cpp
akrion::sdk::PanelDescriptor panel;
panel.id = "scope";                    // ^[a-z][a-z0-9.-]*$, stable across translations
panel.title = "My scope";
panel.icon = "wave";
panel.location = akrion::sdk::PanelLocation::Main; // or Tool
panel.order = 50;
panel.url = QUrl::fromLocalFile(host.packagePath() + "/Panel.qml");
panel.controller = controller.get();
return host.addPanel(panel);
```

The unique key is `pluginId/panel.id`. Duplicate/invalid IDs, empty titles and missing controllers are rejected. The controller belongs to the plugin and must outlive its panel; the GUI destroys panels before stopping plugins. Panels are loaded once at startup; selecting tabs, hiding sidebars, diagnostics and pending plugin changes do not recreate them. Optional `activityProperty` names a notifying boolean controller property; `activeLabel` and `idleLabel` provide text on the tool rail, so status does not rely on color. `order` sorts ascending, followed by the full key. The first available Tool/Main is the fallback when a saved panel is absent.

### Shared QML appearance

Use `import Akrion.Ui as U` in panel QML. The host embeds the module; the installed SDK also supplies `share/akrion/qml/Akrion/Ui` for editor/import discovery. No additional native UI library is needed. The independent example demonstrates a panel using only public SDK declarations and this module. Third-party custom rendering is optional.

`U.Theme` exposes `canvas`, `sidebar`, `surface`, `border`, `text`, `muted`, `accent`, hover/selection/status colors, `fontFamily`, `mono`, `controlHeight` and `radius`. Components: `Label`, `Icon`, `Button`, `TextField`, `ComboBox`, `CheckBox`, `ScrollBar`, `ScrollView`, `Divider`, `Dialog`. Buttons accept `primary`, `glyph`, `hint`. Icons include `wave`, `pulse`, `plug`, `record`, `settings`, `sidebar`, `chevron`, `close`, `play`, `info`, and `grid` (also the fallback).

Read layout with `U.Theme.value("example.scope/scope/width", 224)` and write it with `U.Preferences.setValue(key, value)`. Namespaced keys prevent collisions. `themeMode` accepts `light`, `dark`, `system`; `resetLayout()` clears layout only. Updates are debounced and atomically saved to `AKRION_HOME/appearance.json`; corrupt files are preserved with a diagnostic. Do not put capture settings in this layout store: use the plugin-scoped Host settings instead.

The official `WaveformView.colors` map receives `grid`, `minorGrid`, `muted`, `cursor`, `error`, `warning`, `disabledBand`. Plots and labels update when the shared theme changes; channel colors remain data/user choices. API 1 binaries must be rebuilt with manifest `api: 2` and the new IID; experiment data schemas do not change.

A source may return normalized settings/channel metadata from `Source::configuration()` after opening; the caller passes those to `beginStream`. Data envelopes require a nonnegative `device_time_us` and finite numeric `values`. Sequence and algorithm fields are optional; no experiment-management types appear in the public SDK.

`beginStream` claims the single stream and announces configuration. Pass a registered decoder ID for bytes, or an empty ID for a replay/frame-only source. `ingest` writes raw subscribers first and then dispatches decoded frames; always handle false by stopping acquisition. `endStream` flushes the decoder and announces termination. Sources must cap chunks at 64 KiB; decoders must bound any buffered partial record. Invalid input should produce diagnostic events and allow recovery where possible.

Native code has full process privileges; the SDK is not a sandbox. Install only plugins you trust. GUI rendering callbacks and native crashes are not isolated.
