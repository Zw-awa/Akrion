# NDJSON device protocol

Select the `akrion.ndjson` decoder in the serial panel. Match the device baud rate and use 8 data bits, no parity and 1 stop bit. Send one JSON object per line and terminate each line with `\n`.

```json
{"schema":"akrion.frame/1","device_time_us":20000,"algo_tick":20,"emit_tick":1,"seq":1,"algo_id":1,"algo_enabled":true,"values":{"target":1.0,"actual":0.82,"control":0.31}}
```

| Field | Meaning |
| --- | --- |
| `device_time_us` | Device timestamp in microseconds |
| `algo_tick` | Algorithm execution counter |
| `emit_tick` | Serial reporting counter |
| `seq` | Frame sequence number used to detect gaps |
| `algo_id`, `algo_enabled` | Algorithm identifier and enabled state |
| `values` | Signal names and numeric samples for the waveform channels |

For a 1 kHz control loop reporting at 50 Hz, `algo_tick` advances by 20 each time `emit_tick` advances by one. The example above produces three channels named `target`, `actual` and `control`.

[Frame schema](../schemas/serial-frame.schema.json) · [C sender](../examples/serial_frame_example.c) · [Sample data](../examples/serial-frame.ndjson)

## Recorded files

A run contains the manifest and configuration (`manifest.json`, `config.json`), raw serial data (`serial.raw`), decoded frames (`frames.ndjson`), events (`events.ndjson`) and statistics (`summary.json`). Configure signal mappings to compute MAE and RMSE. Malformed or truncated frames produce diagnostics.
