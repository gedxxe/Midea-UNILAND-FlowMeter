# Verification record

## Software checks on 2026-12-01

| Check | Result |
| --- | --- |
| `bash tests/run_host.sh` | Passed with Git Bash and MinGW on Windows. The model tests covered 14 captured frames, CRC errors, CDAB decoding, freshness, and synthetic rollover. The application simulation exercised autorun, serial commands, OLED states, timeout and recovery, settings restore, and flash logging. |
| `pio run -e heltec_wifi_lora_32_V3` | Passed with PlatformIO Core 6.1.19 and Espressif32 6.9.0. The target used 19,688 bytes of RAM and 370,401 bytes of its application partition. |
| `python tools/export_csv.py serial_capture.txt` | Passed on a synthetic capture containing console text, a sample repeated during export, a malformed record, and a read error event. |

GitHub Actions repeats the host suite and the ESP32-S3 build on Ubuntu for pushes and pull requests.

## Physical checks pending

The profile comes from meter captures and operator comparisons of temperature, pressure, and actual flow with the display. This repository build was compiled without flashing a device. Per-installation profile confirmation, OLED and RS485 behavior on the V3.4 board, real NVS and LittleFS persistence, a 24-hour run, and physical rollover remain open. The [operating guide](OPERATING_GUIDE.md#checking-a-connection) lists the first checks to run with the meter connected.
