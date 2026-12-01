# Plugin host architecture (API 2)

This document specifies the target API 2 architecture and supersedes conflicting older architecture decisions. It is being committed ahead of the implementation; it does not claim that the checkout at this documentation commit already provides these capabilities. Private notes are not part of the public specification.

## Boundary

The host owns the application shell, package/configuration management, dependencies, diagnostics, and owner-scoped registrations. It contains no built-in serial, waveform, algorithm, or experiment implementation. The five official packages have no mandatory dependencies on one another. Sources discover decoder services at use time; recording works without a waveform; replay works without serial acquisition or an algorithm plugin.

The SDK uses Qt Core types and JSON frame envelopes. Required stream data is `device_time_us` (microseconds) and a `values` object of finite channel values. Sequence numbers (`seq`), `host_receive_time_us` and channel metadata are optional; sources should provide sequence numbers to allow loss detection. Algorithm counters are optional metadata, not a host requirement. The recording adapter supplies defaults when translating generic frames into the existing `akrion.frame/1` format.

## Lifecycle and ownership

The host validates manifests and native Qt metadata before instantiating code, resolves dependencies, then starts providers before dependents. Every plugin receives an owner-bound Host object. Commands, panels, services, decoder/source factories and subscriptions are tracked under that owner. Startup failure rolls registrations back; shutdown stops plugins in reverse dependency order. QML objects are destroyed before plugin controllers. Native libraries remain mapped until process exit, avoiding stale Qt type callbacks.

Packages use immutable unique directories. Pending configuration is written atomically, and existing sessions retain their initial registrations until exit. Uninstall changes discovery state, not experiment files or plugin settings. Old package payloads may remain cached while another process uses them; they are never scanned as installed packages. Default packages are installed only for a new profile or on explicit restoration. Safe mode skips all plugin activation.

## Data path

Sources emit chunks of at most 64 KiB. The host delivers raw bytes to recording subscribers before decoding, then broadcasts decoded frames and diagnostics. The same path serves source panels and CLI acquisition. There is one owned live stream; starting a competing source or replay fails explicitly.

Delivery is synchronous on the application thread with backpressure, not an unbounded background queue. Serial buffering is capped at 1 MiB; saturation stops capture with an overload error. A processing interval over 100 ms reports a slow-consumer diagnostic. Raw/frame sink failure propagates to the source and marks recording interrupted. Waveforms retain their own bounded buffer and render envelopes; recording receives full decoded frames. Long native callbacks can still stall the application; process isolation and worker execution are not part of API 2.

## Workbench and appearance

Plugins declare stable panel IDs, titles, icons, Tool/Main placement, order, QML URLs and controllers. The shell sorts declarations and retains loaded panel instances while switching or hiding them. Panel-list notifications are independent of diagnostics and pending plugin changes. The shell has no business-specific tool selection. Equal order values are sorted by the full plugin/panel key.

The GUI owns the `Akrion.Ui` QML module and an appearance store under `AKRION_HOME`; the CLI does not load either. Default light, dark and system themes share tokens, controls and plotting colors. Layout preferences use plugin/panel keys, survive uninstallation and reset only on an explicit layout reset. Narrow workspaces move the channel inspector into a drawer without changing acquisition. This is a split/tab layout, not a general docking system.

## Compatibility

API major, platform, Qt/compiler version, architecture and build mode must match. There is no cross-compiler ABI promise. Native plugins are trusted, same-process code. Existing experiment schemas and archive formats are retained. The original algorithm C ABI remains an extension mechanism inside the algorithm capability, not a universal GUI/protocol ABI.

The API 2 IID is `org.akrion.Plugin/2.0`. API 1 packages are rejected before instantiation, even if the library exists. Rebuild extensions against API 2; matching official defaults can be restored explicitly. No compatibility adapter or automatic replacement of user packages is provided.
