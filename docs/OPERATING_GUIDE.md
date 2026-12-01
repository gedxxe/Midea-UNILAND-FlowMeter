# Wiring and operating the monitor

The monitor starts sending read-only Modbus FC03 requests at boot unless autorun was disabled and saved. Use an approved RS485 test point outside classified gas areas and confirm the bus has a single master. Power the meter separately according to its manual, and keep its supply voltage off the Heltec and transceiver pins.

![RS485 bench prototype](assets/wiring.svg)

The diagram records the earlier bench prototype. A genuine MAX485 is a 5 V part, so its operation at 3.3 V in that setup was outside specification. Use a 3.3 V logic-compatible RS485 transceiver for a new setup and verify the isolation, grounding, termination, and bias required by the installation.

| Signal | Heltec connection |
| --- | --- |
| Transceiver DI | GPIO4, UART1 TX |
| Transceiver RO | GPIO5, UART1 RX |
| Transceiver DE and active-low RE tied together | GPIO6 |
| RS485 A and B | Meter communication terminals |
| Internal OLED | SDA17, SCL18, reset21, Vext36 active low, address 0x3C |

## Polling and display

On factory settings the monitor waits 1,000 ms after each transaction and opens the gauge at 50 Nm³/h full scale. RS485 waits for a quiet gap of about 4 ms, allows up to 100 ms for bus activity to clear, and waits up to 450 ms for a response. After three consecutive failures, the poll gap is at least 5 seconds until a valid response arrives.

The gauge shows standard flow and clears both the number and needle when the reading goes stale. Polling resumes automatically after a link failure and the next valid response restores the display. A paused monitor shows `PAUSED`. When the flow exceeds the gauge scale, the needle stops at the limit and the number still shows the decoded value.

![Illustrated OLED states](assets/oled.svg)

Open the serial monitor at 115200 baud and send one command per line. To change the scale, enter `gauge 30` followed by `save`. To keep the device paused after reset, send `stop`, `autorun off`, and `save`.

| Command | Behavior |
| --- | --- |
| `start`, `stop`, `!` | Resume or pause polling for the current boot. Commands are handled between transactions. |
| `poll` | Request a full read. The display stays paused if polling is stopped. |
| `interval 1000`, `watch flow_std 2` | Set the poll gap to 500–60,000 ms. The older `watch` alias takes 1–60 seconds and starts polling. |
| `gauge 30` | Set the gauge full scale in Nm³/h, from 0.1 to 10,000,000. |
| `oled gauge\|total\|process\|raw\|compare\|health\|auto` | Select a page. `compare` aliases `raw` and `auto` rotates the five pages every 4 seconds. |
| `oled on`, `oled off` | Control OLED power. Acquisition remains available if the OLED is absent. |
| `status`, `stats`, `raw`, `report` | Inspect status, last-good registers, or the fixed meter profile. Check freshness when reading last-good values. |
| `serial on`, `serial off` | Enable or disable per-sample serial NDJSON. |
| `loginterval 10` | Set the flash sample interval to 5–3,600 seconds. |
| `autorun on`, `autorun off`, `save` | Set the boot preference and save settings in NVS. |
| `export`, `info` | Export logs while paused or inspect LittleFS usage. |
| `clear YES`, `fsinit YES` | While paused, delete the two gas logs or format all of LittleFS, respectively. |
| `help` | Show the command list. |

## Capturing data

For a continuous USB capture, run `pio device monitor --baud 115200 --filter log2file`. To download the flash logs, send `stop`, `export`, and `start`, then save the console output as a text file. Both paths can feed the same converter.

```sh
python tools/export_csv.py serial_capture.txt
```

The converter writes `gas_samples.csv` and `gas_events.ndjson` in the current directory. It deduplicates samples by session and sequence, including samples repeated by the status command or log replay. Flash keeps two rolling files of up to 128 KiB each, with a 10-second default sample interval. It never formats on boot. If LittleFS fails to mount, USB serial and polling remain available. Use `fsinit YES` only when the board's stored data can be erased.

## Checking a connection

If the screen stays stale, use `status` to identify the error and check meter power, A/B wiring, and ownership of the bus. If serial runs but the screen is blank, check the OLED detection flag and try `oled on`. If a saved setting fails to persist, check the reply from `save` and confirm it survives a restart.

For the first check at each site, compare the meter LCD, serial values, and OLED across two distinct flow readings. At an approved test point, interrupt and restore communications to check the stale and recovery states. Then restart the Heltec and verify that polling and saved settings return as expected.

The Markdown guides are the source for the PDF manual. With Pandoc on the path and WeasyPrint installed, run `python tools/build_manual.py` to generate a local copy under `docs/`. Run `python tools/make_diagrams.py` to regenerate the architecture and OLED illustrations.
