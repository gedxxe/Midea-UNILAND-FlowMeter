# Midea UNILAND Flow Meter

Firmware and technical documentation for gas flow meter data acquisition in UNILAND Buildings A and B. The Heltec WiFi LoRa 32 V3.4 (ESP32-S3) reads a mapped gas turbine meter over RS485 Modbus RTU, shows the latest readings on its OLED, and records them over USB serial and in LittleFS.

The firmware uses the meter profile established from field captures. Verify the profile on each installation before relying on the readings. LoRa and Wi-Fi telemetry are outside the current firmware, and the [serial data contract](docs/DATA_CONTRACT.md) describes where a downstream integration can start.

## Build and run

Run these commands from the repository root with PlatformIO Core installed. The `heltec_wifi_lora_32_V3` environment targets the V3 board family.

```sh
pio run -e heltec_wifi_lora_32_V3
pio run -e heltec_wifi_lora_32_V3 -t upload
pio device monitor --baud 115200
```

The firmware starts polling automatically on a fresh boot. Review the [wiring and operating guide](docs/OPERATING_GUIDE.md) before attaching RS485, and use an approved test connection outside classified gas areas.

## Work on the project

- [Architecture and data contract](docs/DATA_CONTRACT.md) covers module boundaries, Modbus registers, and NDJSON.
- [Verification](docs/VERIFICATION.md) records what passed on the host and what still needs a physical board or meter. Run the host suite with `bash tests/run_host.sh`.
- [AGENTS.md](AGENTS.md) gives contributors and coding agents the rules for preserving firmware behavior and data compatibility.

Licensed under the [GNU General Public License v3.0](LICENSE).
