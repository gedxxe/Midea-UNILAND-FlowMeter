# Repository guide for coding agents

Read the [README](README.md), [data contract](docs/DATA_CONTRACT.md), and [verification record](docs/VERIFICATION.md) before changing firmware behavior. This firmware polls a fixed gas turbine meter profile on a Heltec WiFi LoRa 32 V3.4. Keep changes scoped to the layer that owns the behavior.

| Area | Files |
| --- | --- |
| Arduino entry point, polling schedule, and commands | `src/main.cpp`, `src/app.cpp`, `include/app.hpp` |
| RS485 UART and Modbus framing | `src/transport.cpp`, `include/transport.hpp` |
| Register decoding, freshness, and counter deltas | `include/model.hpp` |
| OLED, settings, and storage | `src/hmi.cpp`, `src/settings.cpp`, `src/logger.cpp` and their headers |
| Host tests and captured responses | `tests/` |
| Serial capture conversion | `tools/export_csv.py` |

## Compatibility

- Preserve the read-only FC03 profile, register addresses, word order, and units. For an intentional profile change, update the decoder, serial `report`, [profile JSON](docs/meter_profile.json), and tests together.
- Treat the serial commands, NDJSON fields, and NVS namespace as compatibility surfaces. Keep stale readings out of live consumers and preserve null deltas across errors, pauses, and counter drops.
- Keep the receive window clear of OLED transfers, flash writes, and future telemetry work. Hand downstream integrations a decoded sample after validation.
- Run `bash tests/run_host.sh` and `pio run -e heltec_wifi_lora_32_V3` after firmware changes. Record the toolchain build, host simulation, and physical checks according to what was actually run. Upload and meter-bus access require an explicit hardware task.
- Keep `.pio/`, editor state, and field capture files out of version control. Update the relevant Markdown guide when setup, operating behavior, or the data contract changes.
