# Official NDJSON decoder

The `akrion.ndjson` plugin registers decoder service `akrion.ndjson`. It consumes newline-terminated JSON objects; malformed or truncated records produce diagnostics. See [serial frame schema](../schemas/serial-frame.schema.json).

```json
{"schema":"akrion.frame/1","device_time_us":20000,"algo_tick":20,"emit_tick":1,"seq":1,"algo_id":1,"algo_enabled":true,"values":{"target":1.0,"actual":0.82,"control":0.31}}
```

`algo_tick` counts algorithm execution; `emit_tick` counts serial reports. Keeping them separate avoids mistaking reporting frequency for control-loop frequency. This schema belongs to the default protocol/storage adapter, not to every possible decoder.

Recordings preserve `manifest.json`, `config.json`, `serial.raw`, `frames.ndjson`, `events.ndjson`, and `summary.json`. Statistics describe observed facts and explicitly configured MAE/RMSE mappings; there is no automatic algorithm recommendation.
