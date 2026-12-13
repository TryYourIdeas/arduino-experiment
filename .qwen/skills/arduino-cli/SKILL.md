---
name: arduino-cli
description: Develop, compile, upload, and monitor Arduino sketches with arduino-cli. Use when creating sketches, selecting an FQBN or serial port, installing/upgrading cores or libraries, configuring third-party board indexes, compiling or exporting firmware binaries, uploading to a board, opening a serial monitor, managing sketch profiles, or diagnosing arduino-cli errors.
when_to_use: Any Arduino sketch build/deploy task driven from the command line, especially compile/upload/monitor loops, core and library management, FQBN discovery, and arduino-cli configuration.
---

# Arduino CLI Development and Deployment

## Overview

`arduino-cli` provides the Arduino IDE's board manager, library manager, sketch builder, uploader, and serial monitor from one command. This skill covers the full loop: resolve configuration, identify the board, install its core, write the sketch, compile, upload, and monitor.

## Repository overrides (this project)

`AGENTS.md` is authoritative. In this repository:

- All sketches and user projects live in `/mnt/virtual-machines/arduino/user/`.
- AVR/non-Espressif commands use `--config-file /mnt/virtual-machines/arduino/arduino-cli.yaml`.
- ESP32/ESP8266 commands use `--config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml`. All Espressif data, indexes, and downloads stay under `/mnt/virtual-machines/arduino/expressif/`.
- The generic examples below use plain `arduino-cli` and relative sketch paths; add the appropriate `--config-file` and absolute sketch path in this repository.

## 1. Resolve the CLI and configuration

- Prefer an explicit binary: `ARDUINO_CLI`, then `./bin/arduino-cli`, then `arduino-cli` on `PATH`.
- Check the effective setup before building:

```bash
arduino-cli version
arduino-cli config dump --verbose   # includes the active config file path
```

- Global flags work on every command: `--config-file`, `--config-dir`, `--additional-urls`, `--json`, `--log-level`, `--no-log-color`.
- In this repository, `./bin/arduino-cli` is version 1.6.0. A repo-local `arduino-cli.yaml` points all data to `./data`, `./downloads`, and `./user`. The active config is `~/.arduino15/arduino-cli.yaml`; pass `--config-file ./arduino-cli.yaml` when you need the repo file explicitly, or set `ARDUINO_CONFIG_FILE`.
- Commands are independent processes. No daemon is required unless you use the gRPC interface (`arduino-cli daemon`).

## 2. Standard workflow

```bash
# 1. Refresh indexes (one command updates cores and libraries)
arduino-cli update

# 2. Find the port, board name, FQBN, and required core
arduino-cli board list

# 3. Install the core shown in the Core column
arduino-cli core install arduino:avr

# 4. Create and edit the sketch
arduino-cli sketch new Blink
$EDITOR Blink/Blink.ino

# 5. Install any libraries used by the sketch
arduino-cli lib install "Adafruit NeoPixel@1.12.0"

# 6. Compile
arduino-cli compile -b arduino:avr:uno Blink

# 7. Upload
arduino-cli upload -p /dev/ttyACM0 -b arduino:avr:uno Blink

# 8. Monitor serial output
arduino-cli monitor -p /dev/ttyACM0 -b arduino:avr:uno -c 115200
```

Compile and upload in one step:

```bash
arduino-cli compile -b arduino:avr:uno -p /dev/ttyACM0 -u Blink
```

Verify after upload with `-t` (compile `-u -t`, or `upload -t`).

## 3. Boards, ports, and FQBNs

An FQBN is `PACKAGER:ARCHITECTURE:BOARD[:OPTIONS]`, for example `arduino:avr:uno` or `esp32:esp32:esp32`.

- `board list` shows connected ports and, when recognized, the board name, FQBN, and core.
- `board listall <term>` lists every board supported by installed platforms, with FQBNs.
- `board search <term>` searches boards available in the Boards Manager.
- `board details -b <FQBN>` shows board options and programmers; use `--list-programmers`, `-f`, or `--show-properties`.
- `board attach -b <FQBN> -p <PORT> [sketch]` writes `default_fqbn`/`default_port` into the sketch's `sketch.yaml`, so later `compile`, `upload`, and `monitor` can omit `-b`/`-p`.
- Ports with no matching board (for example `/dev/ttyS0` on Linux) are common; do not treat them as the target. An `Unknown` board can still be uploaded to if the FQBN is known.
- Board options go in the FQBN or in `--board-options`, e.g. `arduino:avr:nano:cpu=atmega328old`.

## 4. Cores (platforms)

```bash
arduino-cli core update-index
arduino-cli core search <term> [--all]
arduino-cli core install arduino:avr[@1.8.6]
arduino-cli core list
arduino-cli core upgrade
arduino-cli core uninstall arduino:avr
```

- Install the package/architecture from `board list`'s Core column, not the full FQBN.
- Version-pin with `@VERSION` when reproducibility matters.
- Third-party indexes:
  - ESP32 stable: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
  - ESP8266 stable: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`

```bash
arduino-cli config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json \
  https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32 esp8266:esp8266
```

Without persistent config, pass `--additional-urls <URL>` to every command that needs it.

### Third-party board quick reference

| Board | FQBN | Upload note |
| --- | --- | --- |
| Generic ESP32 Dev Module | `esp32:esp32:esp32` | `LED_BUILTIN` undefined; use a GPIO |
| NodeMCU-32S | `esp32:esp32:nodemcu-32s` | |
| WEMOS D1 MINI ESP32 | `esp32:esp32:d1_mini32` | |
| AI Thinker ESP32-CAM | `esp32:esp32:esp32cam` | 115200 default; `huge_app` has no OTA |
| ESP32S3 Dev Module | `esp32:esp32:esp32s3` | native USB options |
| ESP32C3 Dev Module | `esp32:esp32:esp32c3` | native USB Serial/JTAG |
| Generic ESP8266 Module | `esp8266:esp8266:generic` | default 1 MB map |
| NodeMCU 1.0 (ESP-12E) | `esp8266:esp8266:nodemcuv2` | 4 MB, OTA capable |
| LOLIN(WEMOS) D1 R2 & mini | `esp8266:esp8266:d1_mini` | 4 MB, OTA capable |

- ESP32/ESP8266 upload speed is a **board option**, not an upload flag: `--board-options UploadSpeed=115200` (ESP32) or `--board-options baud=57600` (ESP8266). Encode multiple options in the FQBN with commas, e.g. `esp32:esp32:esp32:UploadSpeed=115200,PartitionScheme=min_spiffs`.
- ESP32 download mode: GPIO0 LOW at reset; hold **BOOT** if `Connecting...` stalls.
- ESP8266 download mode: GPIO0 LOW, GPIO15 LOW, GPIO2 HIGH, CH_PD HIGH; NodeMCU/D1 boards auto-reset.
- Native USB ESP32 variants may need `CDCOnBoot=cdc` (and on S3 `USBMode=hwcdc`; TinyUSB upload `UploadMode=cdc`) for `Serial` output or upload.
- Full details, option tables, and OTA instructions: `references/third-party-boards.md`.

## 5. Sketch layout and profiles

- The sketch folder name must match the main `.ino` file: `Blink/Blink.ino`.
- Put additional `.cpp`/`.h` files in the sketch root or under `src/`; use `data/` only for platform-specific filesystem images.
- `sketch new <Name>` creates the boilerplate; `-f` overwrites an existing `.ino`.
- `sketch archive <sketch> [archive.zip]` packages the sketch (`--include-build-dir` to include build output).
- Build profiles live in `sketch.yaml`:

```bash
arduino-cli profile create -m uno -b arduino:avr:uno --set-default Blink
arduino-cli profile lib add "Adafruit NeoPixel@1.12.0" -m uno
arduino-cli compile -m uno Blink
```

- With a default profile or `board attach` defaults, `compile Blink` may resolve FQBN and port without flags. Do not rely on that in CI; pass them explicitly.

## 6. Libraries

```bash
arduino-cli lib search "name:neopixel"
arduino-cli lib search dependencies:IRremote
arduino-cli lib install "Adafruit NeoPixel@1.12.0"
arduino-cli lib list
arduino-cli lib deps "Adafruit NeoPixel"
arduino-cli lib examples "Adafruit NeoPixel" -b arduino:avr:uno
arduino-cli lib upgrade
```

- Search supports qualifier-value syntax: `name=`, `name:`, `author=`, `provides:`, `category=`, `dependencies:`, `maintainer=`.
- Omit `@VERSION` for latest, or pin the version in committed projects.
- Ad-hoc library paths for one build: `--library <root>` for a single library or `--libraries <dir>` for a collection.
- `--git-url` and `--zip-path` require `library.enable_unsafe_install: true` and are for development only.

## 7. Compile

```bash
arduino-cli compile -b <FQBN> [flags] <sketch>
```

Useful flags:

| Flag | Purpose |
| --- | --- |
| `-e, --export-binaries` | Copy built binaries into the sketch folder |
| `--output-dir <dir>` | Write build artifacts to a specific directory |
| `--build-path <dir>` | Reuse a specific build directory (also for upload) |
| `--build-property key=value` | Override a build property; repeatable |
| `--board-options key=value` | Set board menu options without a long FQBN |
| `-j, --jobs N` | Parallel compiler jobs (0 = all cores) |
| `--warnings none\|default\|more\|all` | Compiler warning level |
| `--clean` | Discard cached build output |
| `--only-compilation-database` | Generate `compile_commands.json` without compiling |
| `--show-properties[=unexpanded]` | Print resolved build properties |
| `-v, --verbose`, `-q, --quiet` | More or less output |

- Identify the failure from the first error line, not the summary tail.
- Artifacts vary by platform: `.hex`/`.eep` (AVR), `.bin`, `.uf2`, `.elf`.
- `compile --fqbn ... --preprocess` prints preprocessed source instead of building.

## 8. Upload

```bash
arduino-cli upload -p <PORT> -b <FQBN> [flags] <sketch>
```

- Upload does not compile. Point it at existing artifacts with `--input-dir <dir>`, `--build-path <dir>`, or `--input-file <file>`.
- `-t, --verify` verifies after writing.
- `-P, --programmer <id>` uses an external programmer (e.g. `atmel_ice`, `usbasp`) instead of the bootloader.
- `-l, --protocol` selects the port protocol (e.g. `serial`, `network`); `--upload-field key=value` supplies required fields.
- OTA / network example:

```bash
arduino-cli upload -p 192.168.10.1 -b arduino:avr:uno --upload-field password=abc Blink
```

- ESP32/ESP8266 upload speed is set through board options, not an upload flag: `--board-options UploadSpeed=115200` (ESP32) or `--board-options baud=57600` (ESP8266). Hold **BOOT** (ESP32) or pull GPIO0 low (ESP8266) if the uploader stalls at `Connecting...`.
- arduino-cli 1.6.0 rejects a manually typed IP for `--protocol network` with `port not found`. Use a network port discovered by arduino-cli, or call the platform's bundled `espota.py`; see `references/third-party-boards.md`.
- Confirm the port and FQBN before uploading. Wrong port/programmer can leave a board unresponsive; ask when the board identity is ambiguous.

## 9. Serial monitor

```bash
arduino-cli monitor -p <PORT> -b <FQBN> -c 115200
arduino-cli monitor -p <PORT> --describe   # list settings and allowed values
arduino-cli monitor -p <PORT> -c baudrate=115200,dtr=on --timestamp
```

- `-c/--config` takes `<ID>=<value>` pairs; the bare `-c 115200` shorthand sets baud rate.
- Settings include `baudrate`, `dtr`, `rts`, `bits`, `parity`, `stop_bits`.
- The monitor holds the port exclusively. Stop it before uploading.
- It streams until interrupted. In automation, wrap it with `timeout 10 ...` or `-q`.

## 10. Configuration essentials

Precedence: command-line flags > environment variables > config file > defaults.

- Config file search: `--config-file`, then `ARDUINO_CONFIG_FILE`, then `ARDUINO_DIRECTORIES_DATA`.
- Env vars replace dots with underscores and start with `ARDUINO`: `ARDUINO_DIRECTORIES_USER`, `ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS` (space-separated), `ARDUINO_LOGGING_LEVEL`.
- Manage the file with `config init|set|add|remove|delete|get|dump`.
- Key sections: `board_manager.additional_urls`, `directories.data|downloads|user`, `library.enable_unsafe_install`, `sketch.always_export_binaries`, `logging.level|file|format`, `build_cache.*`, `network.proxy|connection_timeout`, `daemon.port`, `metrics.*`.

See `references/configuration.md` for the full key list and examples.

## 11. Verification and safety

1. Run `core list` before compiling; a missing core otherwise triggers a long install mid-task.
2. Confirm `board list` shows a real port plus the intended FQBN. Never guess an FQBN from an `Unknown` row.
3. Compile before every upload; confirm the artifact and byte size look sane.
4. Upload is a hardware write. Re-check port/FQBN when more than one board is connected.
5. After upload, monitor at the sketch's baud rate. Silence is not proof of failure if the sketch prints nothing.
6. For ESP32/ESP8266, verify the exact board variant before flashing: partition scheme, PSRAM/flash mode, and USB CDC options change both the build and whether the board boots. Prefer `board details -b <FQBN>` over guessing.
7. `--json` produces scriptable output for `board list`, `board details`, `core list`, `lib search`, and `config dump`.
8. Do not delete `directories.data`; it contains installed cores and indexes. `cache clean` only clears download staging.

## Resources

- `references/commands.md` — command and flag reference, JSON output shapes.
- `references/configuration.md` — configuration keys, precedence, env vars, project-local setup.
- `references/third-party-boards.md` — ESP32/ESP8266 indexes, FQBNs, board options, bootloader and OTA specifics.
- `references/troubleshooting.md` — common errors, causes, and fixes.
- `scripts/deploy.sh` — auto-detect board/port, compile, upload, optional monitor; supports `--config-file` and `--board-options`.
