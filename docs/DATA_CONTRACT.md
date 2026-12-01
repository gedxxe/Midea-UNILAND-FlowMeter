# From meter registers to serial data

The firmware reads one Modbus block per poll. The transport controls the half-duplex UART and validates the RTU response, then the model decodes it into a sample. The application owns the polling schedule and decides when to update the OLED, send serial output, or write a log. Decoding and sample state can run in host tests without Arduino or the RS485 driver.

![Firmware data path](assets/architecture.svg)

## Modbus profile

The profile uses slave 1 at 9600 baud, 8N1, and FC03. It reads 12 holding registers starting at zero-based PDU address 0. The complete request is `01 03 00 00 00 0C 45 CF`. Each value is a Float32 in CDAB order, with the low word first.

| PDU address | Field | Unit |
| --- | --- | --- |
| 0x0000 | Temperature | °C |
| 0x0002 | Pressure | kPa |
| 0x0004 | Actual flow | m³/h |
| 0x0006 | Standard flow | Nm³/h |
| 0x0008 | Cumulative high component | |
| 0x000A | Cumulative low component | |

The standard conditions specified by the meter manual are 20 °C and 101.325 kPa. Instantaneous flow values use the decoded values directly. The cumulative total is `double(high) * 100.0 + double(low)` in Nm³. The decoder requires an integer high component and a low component in `[0, 100)`. The rollover formula passed a synthetic test and still needs observation on the physical meter.

The defaults are available as [meter_profile.json](meter_profile.json). The serial `report` command returns a compact representation of the same profile. Captured responses in [the host fixtures](../tests/field_frames.hpp) exercise byte order, CRC, and cumulative decoding.

## Serial and flash records

The USB serial console runs at 115200 baud and mixes NDJSON with human-readable output. A live parser should read complete lines, accept JSON objects by their `event` value, and skip console text. Exclude the sample after the `LAST GOOD SAMPLE` marker from live ingestion because it belongs to a `status` response and can represent old data. A manual `poll` while paused can emit a valid one-shot sample with the same shape, so use the console in normal polling mode when collecting a continuous feed.

| Sample fields | Meaning |
| --- | --- |
| `session`, `seq`, `ms` | Boot session ID, successful-read sequence, and milliseconds since boot |
| `flow_std`, `total_std`, `actual_flow` | Standard flow in Nm³/h, standard total in Nm³, and actual flow in m³/h |
| `temperature`, `pressure` | °C and kPa |
| `high`, `low` | Cumulative components used to reconstruct the total |
| `delta`, `counter_drop` | Change in Nm³ or JSON `null`, plus a flag when the total decreases |
| `rtt_ms`, `raw` | Response latency and 12 unsigned register words in wire order |

For multiple monitors, assign a stable source ID at ingestion and deduplicate by `(source_id, session, seq)`. Add the collector's UTC receipt timestamp separately. The firmware supplies boot-relative time, and `seq` advances only on a successful read. Flash stores a subset of samples and uses the same fields. The `export` command identifies replay with `BEGIN NDJSON` and `END NDJSON`, so a collector can keep historical records out of the live feed. The CSV tool is intended for one monitor per capture.

A delta is available only across consecutive successful reads without an error or pause between them. When the total drops, the firmware raises `counter_drop` and leaves `delta` null. The live source can go silent during a fault or pause, so consumers should expire readings based on arrival time and the expected poll interval. Flash logs also contain sampled `read_error` events with `session`, `ms`, `status`, and `consecutive`.

## Where to add an integration

Use the documented serial stream for a host-side collector. For firmware-side telemetry, the integration point is the successful-read path in `App::complete` after the validated sample is accepted into state. Keep transport and decoding independent of the downstream protocol. Queue or hand off the sample there and service outbound work outside the RTU receive window.
