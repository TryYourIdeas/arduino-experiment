# Third-party boards: ESP32 and ESP8266

Tested 2026-12-13 with arduino-cli 1.6.0, `esp32:esp32@4.0.0`, and `esp8266:esp8266@3.1.2`. Board option IDs are version-specific; confirm with `arduino-cli board details -b <FQBN>`.

> **Repository override:** in this project, do not run the generic `config add` sequence below. Use `--config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml`, which routes Espressif data/downloads to `/mnt/virtual-machines/arduino/expressif/` and sketches to `/mnt/virtual-machines/arduino/user/`. See `AGENTS.md`. The generic commands are kept for other environments.

## Package index URLs

| Platform | Index |
| --- | --- |
| ESP32 stable | `https://espressif.github.io/arduino-esp32/package_esp32_index.json` |
| ESP32 development | `https://espressif.github.io/arduino-esp32/package_esp32_dev_index.json` |
| ESP8266 stable | `https://arduino.esp8266.com/stable/package_esp8266com_index.json` |

ESP32 China mirrors (use only if GitHub downloads are slow or blocked):

- `https://git.espressif.com.cn/espressif/arduino-esp32/raw/branch/gh-pages/package_esp32_index_cn.json`
- `https://git.espressif.com.cn/espressif/arduino-esp32/raw/branch/gh-pages/package_esp32_dev_index_cn.json`

## Install

Persistent configuration:

```bash
arduino-cli config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json \
  https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli core install esp8266:esp8266
arduino-cli core list
```

One-off, without changing config (repeat `--additional-urls` on every related command):

```bash
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

Pin versions in reproducible projects:

```bash
arduino-cli core install esp32:esp32@4.0.0
arduino-cli core install esp8266:esp8266@3.1.2
```

Package IDs are `esp32:esp32` and `esp8266:esp8266`; the architecture after the colon is also the FQBN's second field.

## ESP32

### Common FQBNs

| Board | FQBN | Notes |
| --- | --- | --- |
| Generic ESP32 Dev Module | `esp32:esp32:esp32` | 4 MB flash; `LED_BUILTIN` is often undefined |
| NodeMCU-32S | `esp32:esp32:nodemcu-32s` | common ESP32-WROOM dev board |
| WEMOS D1 MINI ESP32 | `esp32:esp32:d1_mini32` | |
| LOLIN D32 | `esp32:esp32:d32` | |
| ESP32-WROOM-DA | `esp32:esp32:esp32da` | dual antenna |
| ESP32 Wrover Module | `esp32:esp32:esp32wrover` | external PSRAM variants |
| AI Thinker ESP32-CAM | `esp32:esp32:esp32cam` | 115200 upload default; `huge_app` partition |
| ESP32S2 Dev Module | `esp32:esp32:esp32s2` | native USB options |
| ESP32S3 Dev Module | `esp32:esp32:esp32s3` | native USB; QSPI/OPI PSRAM options |
| ESP32S3 Dev Module Octal (WROOM2) | `esp32:esp32:esp32s3-octal` | OPI flash/PSRAM |
| ESP32C3 Dev Module | `esp32:esp32:esp32c3` | native USB Serial/JTAG |
| ESP32C6 Dev Module | `esp32:esp32:esp32c6` | native USB Serial/JTAG |
| ESP32H2 Dev Module | `esp32:esp32:esp32h2` | IEEE 802.15.4 |

Find the exact list with `arduino-cli board listall | grep -i esp32`.

### Common board options

Pass options in the FQBN (`esp32:esp32:esp32:UploadSpeed=115200,FlashMode=dio`) or with `--board-options UploadSpeed=115200,FlashMode=dio`.

| Option | Typical values | Effect |
| --- | --- | --- |
| `UploadSpeed` | `921600` (default), `460800`, `230400`, `115200` | Serial upload baud rate |
| `CPUFreq` | `240`, `160`, `80`, `40`, `20`, `10` | CPU clock in MHz |
| `FlashMode` | `qio`, `dio` | SPI flash mode |
| `FlashFreq` | `80`, `40` | Flash clock in MHz |
| `FlashSize` | `4M`, `8M`, `16M`, `2M` | Physical flash size |
| `PartitionScheme` | `default`, `min_spiffs`, `huge_app`, `no_ota`, ... | App/filesystem/OTA layout |
| `PSRAM` | `disabled`, `enabled`, `opi` (S3) | External PSRAM |
| `EraseFlash` | `none`, `all` | Full erase before upload |
| `DebugLevel` | `none`, `error`, `warn`, `info`, `debug`, `verbose` | Core log level |
| `CDCOnBoot` | `default`, `cdc` | USB CDC Serial on boot (S2/S3/C3/C6/H2) |
| `USBMode` | `hwcdc`, `default` (S3) | Hardware CDC+JTAG vs TinyUSB |
| `UploadMode` | `default`, `cdc` (S3) | UART/hardware CDC vs TinyUSB CDC |
| `JTAGAdapter` | `default`, `builtin`, `external`, `bridge` | Debug adapter |
| `LoopCore`, `EventsCore` | `1`, `0` | Pin Arduino loop/events to a core |

`arduino-cli board details -b esp32:esp32:esp32` prints the authoritative option keys and values for the installed version.

### Serial compile and upload

```bash
arduino-cli compile -b esp32:esp32:esp32 Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 Blink
arduino-cli compile -b esp32:esp32:esp32 -p /dev/ttyUSB0 -u Blink
```

Lower the upload speed when the link is unreliable:

```bash
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 \
  --board-options UploadSpeed=115200 Blink
```

Full chip erase (clears NVS and stale partition data):

```bash
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 \
  --board-options EraseFlash=all,UploadSpeed=115200 Blink
```

Board options affect compilation too, so pass the same `--board-options` to `compile` (or encode them in the FQBN) when they change the build: `PartitionScheme`, `PSRAM`, `CDCOnBoot`, `USBMode`, `FlashSize`, `CPUFreq`.

ESP32 build artifacts (in `<sketch>/build/esp32.esp32.<board>/` when using `--export-binaries`):

- `<sketch>.ino.bin` — application image
- `<sketch>.ino.bootloader.bin`
- `<sketch>.ino.partitions.bin`
- `<sketch>.ino.merged.bin` — full flash image at `0x0`
- `boot_app0.bin`

### Bootloader mode

The ESP32 must be in download mode: **GPIO0 LOW while EN/RESET is released**.

- Most devkits auto-reset through DTR/RTS; no action needed.
- If upload stalls at `Connecting...` or reports `Failed to connect to ESP32: Timed out waiting for packet header`, hold **BOOT**, tap **EN/RESET**, then release BOOT after the upload starts.
- Common causes: charge-only USB cable, USB hub/power, incorrect port, something wired to TX/RX, insufficient power.
- Lower `UploadSpeed` to `115200` for long or poor cables.

### Native USB vs UART

Many S2/S3/C3/C6/H2 boards expose two connectors or two USB modes:

- **UART connector** (CP210x/CH340): use the normal serial port, keep CDC off (`CDCOnBoot=default`), set `USBMode=default` if present.
- **Native USB connector** ("Espressif USB JTAG/serial debug unit"): enable USB CDC (`CDCOnBoot=cdc`), and on S3 set `USBMode=hwcdc`; for TinyUSB upload, set `UploadMode=cdc`. A sketch compiled without CDC may print nothing on the native USB port.

If `Serial.print` works over UART but not USB (or vice versa), revisit `CDCOnBoot`, `USBMode`, and `UploadMode` before changing code.

### ESP32-specific gotchas

- `LED_BUILTIN` is **not defined** for the generic `esp32:esp32:esp32` board (verified with 4.0.0). Define the GPIO explicitly, e.g. `#define LED_PIN 2`.
- ESP32-CAM defaults to `UploadSpeed=115200` and `PartitionScheme=huge_app` (no OTA). For OTA, switch to an OTA-capable partition such as `min_spiffs` and keep the sketch small.
- ESP32-S3 modules with OPI PSRAM (for example WROOM-2) can boot-loop with default QSPI settings. Set `PSRAM=opi` (or use the `esp32s3-octal` board) and match Flash mode/frequency to the module.
- A `Sketch too big` error often means the partition scheme, not the physical flash, is too small. Change `PartitionScheme` before shrinking code.
- The first ESP32 build is slow (large SDK); subsequent builds reuse the build cache.

### ESP32 OTA

Requirements:

1. The sketch implements OTA (for example the `ArduinoOTA` library) and is flashed once over serial.
2. The partition scheme includes OTA slots (`default`, `min_spiffs`, etc., not `huge_app`/`no_ota`).
3. The board is reachable on the network and the OTA password matches.

Platform support: ESP32 boards define `upload.tool.network=esp_ota`, whose recipe is:

```text
tools.esp_ota.upload.pattern={cmd} -i {upload.port.address} -p {upload.port.properties.port} "--auth={upload.field.password}" -f "{build.path}/{build.project_name}.bin"
```

arduino-cli 1.6.0 still rejects a manually supplied IP with:

```text
Error getting port metadata: port not found: <ip> network
```

This is upstream issue [#3062](https://github.com/arduino/arduino-cli/issues/3062). Use a network port that arduino-cli discovered (for example via mDNS), or call the bundled `espota.py` directly after compiling:

```bash
DATA=$(arduino-cli config get directories.data)
VERSION=$(arduino-cli core list --json | jq -r '.platforms[] | select(.id=="esp32:esp32") | .installed_version')
python3 "$DATA/packages/esp32/hardware/esp32/$VERSION/tools/espota.py" \
  -i <BOARD_IP> -p 3232 -a '<OTA_PASSWORD>' \
  -f Blink/build/esp32.esp32.esp32/Blink.ino.bin
```

`espota.py` defaults: ESP32 port `3232`, password prompted if `-a` is omitted. This transfers the application image; the bootloader and partition table are not rewritten.

## ESP8266

### Common FQBNs

| Board | FQBN | Notes |
| --- | --- | --- |
| Generic ESP8266 Module | `esp8266:esp8266:generic` | bare ESP-12/ESP-07; default 1 MB flash map |
| NodeMCU 1.0 (ESP-12E) | `esp8266:esp8266:nodemcuv2` | 4 MB, OTA capable |
| LOLIN(WEMOS) D1 R2 & mini | `esp8266:esp8266:d1_mini` | 4 MB, OTA capable |
| LOLIN(WEMOS) D1 mini Pro | `esp8266:esp8266:d1_mini_pro` | 16 MB variants |
| LOLIN(WEMOS) D1 mini Lite | `esp8266:esp8266:d1_mini_lite` | 1 MB |
| Adafruit Feather HUZZAH ESP8266 | `esp8266:esp8266:huzzah` | 4 MB |

Find the exact list with `arduino-cli board listall | grep -i esp8266`.

### Common board options

| Option | Typical values | Effect |
| --- | --- | --- |
| `baud` | `115200` (default), `57600`, `230400`, `460800`, `921600`, `3000000` | Serial upload speed |
| `eesz` | `4M2M`, `4M1M`, `1M64`, `512K32`, `autoflash` | Flash size and filesystem/OTA split |
| `xtal` | `80`, `160` | CPU frequency |
| `CrystalFreq` | `26`, `40` | Crystal frequency |
| `FlashMode` | `dout`, `dio`, `qout`, `qio` | SPI flash mode |
| `FlashFreq` | `40`, `80`, `20`, `26` | Flash clock |
| `ResetMethod` | `nodemcu` (DTR), `ck` (no DTR), `nodtr_nosync`, `no_sync` | How the uploader resets the board |
| `wipe` | `none`, `sdk`, `all` | Erase only sketch, WiFi settings, or everything |
| `ssl` | `all`, `basic` | TLS cipher set |
| `lvl` | `None`, `SSL`, ... | Debug modules compiled in |
| `ip` | `lm2f`, `hb2f`, `lm6f`, ... | lwIP variant |
| `mmu` | `3232`, `4816`, ... | Cache/IRAM split |
| `led` | `2`, `16`, ... | Builtin LED GPIO |

`arduino-cli board details -b esp8266:esp8266:nodemcuv2` prints the authoritative keys and values.

### Serial compile and upload

```bash
arduino-cli compile -b esp8266:esp8266:nodemcuv2 Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 Blink
arduino-cli compile -b esp8266:esp8266:nodemcuv2 -p /dev/ttyUSB0 -u Blink
```

Lower the speed for unreliable adapters/cables:

```bash
arduino-cli upload -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 \
  --board-options baud=57600 Blink
```

Wipe WiFi settings while uploading:

```bash
arduino-cli upload -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 \
  --board-options wipe=sdk,baud=115200 Blink
```

ESP8266 build artifacts: `<sketch>.ino.bin` (flashed at `0x0`), `<sketch>.ino.elf`, `<sketch>.ino.map`.

### Bootloader mode and reset wiring

ESP8266 enters bootloader mode with **GPIO0 LOW**, **GPIO15 LOW**, **GPIO2 HIGH**, and **CH_PD/EN HIGH** at reset.

- NodeMCU/D1 mini boards have USB-serial auto-reset; `ResetMethod=nodemcu` uses DTR/RTS.
- Bare modules wired with a `ck`-style adapter need `ResetMethod=ck` (no DTR) and manual GPIO0/reset handling.
- If upload fails at `Connecting...` or `espcomm_sync failed`:
  1. Confirm the correct board/FQBN and port.
  2. Hold GPIO0 low, reset, then release GPIO0 and retry.
  3. Reduce `baud` to `57600`.
  4. Use a data-capable cable, direct USB port, and adequate 3.3 V supply.
  5. Check GPIO15 is pulled low, GPIO2 and CH_PD are high.
  6. Verify the USB-serial adapter with a TX-RX loopback.
- Boot ROM messages appear at **74880 baud**; the sketch's own output uses its `Serial.begin` baud (commonly 115200).

Serial monitor without holding the board in reset (`ck`-style wiring can be held by DTR/RTS):

```bash
arduino-cli monitor -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 \
  -c 115200,dtr=off,rts=off
```

### ESP8266 OTA

Requirements:

1. Sketch implements OTA via `ArduinoOTA`/`Update` and is flashed once over serial.
2. An OTA-capable flash map is selected (`4M2M`, `4M1M`, etc. on 4 MB boards). A 512 KB ESP-01 cannot fit two images.
3. Board and computer are on the same network; the OTA password matches.

The ESP8266 platform has a legacy `upload.network_pattern`, but common boards do not define a `network` upload tool. Use the bundled `espota.py` directly (default ESP8266 OTA port **8266**):

```bash
DATA=$(arduino-cli config get directories.data)
VERSION=$(arduino-cli core list --json | jq -r '.platforms[] | select(.id=="esp8266:esp8266") | .installed_version')
python3 "$DATA/packages/esp8266/hardware/esp8266/$VERSION/tools/espota.py" \
  -i <BOARD_IP> -p 8266 -a '<OTA_PASSWORD>' \
  -f Blink/build/esp8266.esp8266.nodemcuv2/Blink.ino.bin
```

The platform's Arduino IDE integration also advertises OTA ports over mDNS; if `arduino-cli board list` shows a `network` port for the board, that discovered port is the one arduino-cli accepts.

## Quick troubleshooting matrix

| Symptom | Cause | Fix |
| --- | --- | --- |
| `Failed to connect to ESP32: Timed out waiting for packet header` | Not in download mode, bad cable/power, wrong port | Hold BOOT during reset; lower `UploadSpeed` to 115200; change cable/port |
| `Could not open /dev/ttyUSB0` | Driver or permissions | Install CP210x/CH340 driver; add user to `dialout` |
| ESP32-S3/C3 native USB port missing | CDC/USB mode mismatch | `CDCOnBoot=cdc`; S3 also `USBMode=hwcdc`, TinyUSB upload `UploadMode=cdc` |
| No serial output on native USB | CDC not enabled in build | Recompile with `CDCOnBoot=cdc` |
| `LED_BUILTIN was not declared` | Generic ESP32 board lacks the macro | Use an explicit GPIO |
| ESP32-S3 boot loop with PSRAM module | Wrong PSRAM/flash mode | `PSRAM=opi` or `esp32:esp32:esp32s3-octal` |
| `Sketch too big` | Partition scheme too small | Choose a larger app partition (`PartitionScheme`) |
| `espcomm_sync failed` / ESP8266 connect failure | Boot mode, wiring, speed | GPIO0 low at reset; check GPIO15/2/CH_PD; `baud=57600`; correct `ResetMethod` |
| OTA `port not found` | arduino-cli cannot synthesize a network port from a manual IP | Use a discovered port or call `espota.py` directly |
| OTA transfer fails | No OTA partition, no OTA sketch, wrong password/port, insufficient space | Flash serially once; use 4 MB OTA map; verify port 3232 (ESP32) or 8266 (ESP8266) |

## Sources

- ESP32 installation and board indexes: https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html
- ESP32 upload troubleshooting: https://docs.espressif.com/projects/arduino-esp32/en/latest/troubleshooting.html
- ESP8266 installation index: https://arduino-esp8266.readthedocs.io/en/latest/installing.html
- ESP8266 upload failures: https://arduino-esp8266.readthedocs.io/en/latest/faq/a01-upload-failed.html
- ESP8266 OTA: https://arduino-esp8266.readthedocs.io/en/latest/ota_updates/readme.html
- Manually supplied network IP issue: https://github.com/arduino/arduino-cli/issues/3062