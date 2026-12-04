# Midea UNILAND Flow Meter

Standalone firmware and technical documentation for reading a gas turbine flow meter (GB/T 18940 type, profile key `gas-turbine`). The Heltec WiFi LoRa 32 V3.4 (ESP32-S3) reads the meter over RS485 Modbus RTU, shows the latest readings on its OLED, and records them over USB serial and in LittleFS.

The register map was identified from field captures and compared with the meter display. This repository keeps that profile, its captured response fixtures and the serial data contract as the reference.

For deployment with the website, use the combined Energy Station firmware in [esp32-modbus-energy](https://github.com/gedxxe/esp32-modbus-energy) 4.1.0-rc.1 or later. It runs the same profile in its Gas turbine flow meter mode, alongside the power meter mode, and adds the DS3231 hourly records, alarms and the HTTPS uplink. Its [flow meter guide](https://github.com/gedxxe/esp32-modbus-energy/blob/main/docs/FLOW_METER.md) covers wiring on the Rev.3 board and website provisioning. This standalone firmware has no Wi-Fi or LoRa telemetry and uses a different RS485 pin assignment (GPIO4/5/6).

## Build and run

Run these commands from the repository root with PlatformIO Core installed. The `heltec_wifi_lora_32_V3` environment targets the V3 board family.

On Windows, this project keeps its PlatformIO packages in `%USERPROFILE%\.platformio-gasflow`. Its `espressif32@6.9.0` toolchain uses Arduino 2.0.17 and needs its own packages alongside the Energy Station's pioarduino toolchain. The first build downloads the packages into the isolated directory. If your shell has no `USERPROFILE`, set `PLATFORMIO_CORE_DIR` to a dedicated directory such as `$HOME/.platformio-gasflow` for this project. Keep any `PLATFORMIO_CORE_DIR` or `PLATFORMIO_PACKAGES_DIR` override scoped to the project that needs it.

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
