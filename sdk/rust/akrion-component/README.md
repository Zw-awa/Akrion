# Akrion Rust Component SDK

This crate mirrors the stable C ABI used by Akrion components. A component receives a
pointer-and-length input view and writes declared `channel_id/value` outputs into a host-owned
buffer. Component state is allocated and released by the component library itself.

The crate exports `akrion_component_entry_v1`. Akrion registers built-in
components statically. See the [C interface](../../../include/akrion/component.h)
for the shared data types and callbacks.

Run the SDK tests from the repository root.

```powershell
cargo test --manifest-path sdk/rust/akrion-component/Cargo.toml
```
