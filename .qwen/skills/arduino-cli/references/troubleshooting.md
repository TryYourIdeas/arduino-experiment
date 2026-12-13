# Troubleshooting arduino-cli

## First-response diagnostics

```bash
arduino-cli version
arduino-cli config dump --verbose
arduino-cli core list
arduino-cli board list
arduino-cli board listall <board-name>
arduino-cli compile -b <FQBN> -v <sketch>
arduino-cli upload -p <PORT> -b <FQBN> -v <sketch>
```

The `Using config file:` line from `config dump --verbose` explains most "my core/library disappeared" surprises: a different data directory is in effect.

## Build and platform errors

| Symptom | Cause | Fix |
| --- | --- | --- |
| `Platform 'packager:arch' not found` or "platform not installed" | Core missing for the selected FQBN | `arduino-cli core install packager:arch`, then retry |
| `Invalid FQBN` / `Unknown FQBN` | Typo, wrong board ID, or core not installed | `arduino-cli board listall <name>` and copy the exact FQBN |
| `no FQBN provided` | No `-b`, no `sketch.yaml` default, no profile | Pass `-b`, or `board attach -b ...`, or `profile create` |
| `fatal error: SomeLib.h: No such file or directory` | Library not installed for this project/data dir | `arduino-cli lib install SomeLib`; confirm `lib list` uses the same config |
| `Multiple libraries were found for "X.h"` | Duplicate library names in user/builtin paths | Remove or pin one path; use `--library <root>` for an explicit choice |
| `Sketch too big` / low dynamic memory | Firmware exceeds flash/RAM | Reduce code/buffers, change board options, or choose a larger board |
| `Error during build: exit status 1` | Generic compiler failure | Read the first compiler error above the summary; rerun with `-v` |
| Build suddenly fails after upgrade | Core/library version changed | Pin versions with `@VERSION`; use `outdated` before bulk `upgrade` |

## Port and upload errors

| Symptom | Cause | Fix |
| --- | --- | --- |
| Port missing from `board list` | Charge-only cable, missing driver, udev issue, or board not in bootloader mode | Try another cable/port, install drivers, press reset, use `--discovery-timeout 10s` |
| `Permission denied` opening `/dev/ttyACM*` | User lacks serial access (Linux) | Add user to `dialout` (`sudo usermod -aG dialout $USER`), re-login; verify with `groups` |
| `Device or resource busy` | Serial monitor or another program holds the port | Stop `arduino-cli monitor`, IDE serial monitor, or `screen`/`minicom` |
| `avrdude: ser_open(): can't open device` | Wrong port or permissions | Re-run `board list`; confirm the exact device path |
| `avrdude: stk500_recv(): programmer is not responding` | Wrong board/processor option, wrong port, or bootloader mismatch | Confirm FQBN and board options (e.g. Nano `cpu=atmega328old`); press reset during upload |
| `No new serial port detected` | Informational on boards that do not reset into a new port | Usually harmless; check whether the upload still completed |
| Upload succeeds but sketch does not run | Wrong board option, brown-out/reset, or code issue | Verify FQBN options, power, and monitor output |
| Need a non-bootloader programmer | Board lacks USB bootloader or bootloader is damaged | `upload -P <programmer>`; list with `board details -b <FQBN> --list-programmers` |
| OTA upload rejected | Missing credentials/fields or wrong protocol | `-l network`, `--upload-field password=...`, confirm IP/port and board OTA support |

## Monitor problems

| Symptom | Cause | Fix |
| --- | --- | --- |
| No output | Sketch prints nothing, wrong baud, or board held in reset | Match the sketch's `Serial.begin(...)`; try `-c 115200`; press reset |
| Garbage characters | Baud mismatch | Use the exact baud rate from `Serial.begin` |
| Monitor exits immediately | Port closed/reset or another process grabbed it | Check permissions and port ownership; rerun with `-v` |
| Automation never returns | Monitor streams indefinitely | Wrap in `timeout 10 arduino-cli monitor ...` or use `-q` |
| Need to know valid settings | Unknown DTR/RTS/baud support | `arduino-cli monitor -p <PORT> --describe` |

## Core and library management

| Symptom | Cause | Fix |
| --- | --- | --- |
| `core search` finds nothing after adding a URL | Index not refreshed | Run `arduino-cli core update-index` (with `--additional-urls` if not persisted) |
| Third-party core disappears on another command | `--additional-urls` is per-command | Put the URL in `board_manager.additional_urls` or repeat the flag |
| Download/checksum failure | Network/proxy issue or stale index | Retry with `-v`, set `network.proxy`, rerun `update-index` |
| Checksum mismatch only for a dev package | Package fails validation | Only in development, set `board_manager.enable_unsafe_install: true`; never in production |
| `lib install --git-url` rejected | Unsafe installs disabled | Set `library.enable_unsafe_install: true` (development only) |
| Installed library not used | Different `directories.user` or duplicate name | Check `config dump --verbose`, `lib list`, then pin path/version |

## ESP32 and ESP8266

| Symptom | Cause | Fix |
| --- | --- | --- |
| `Failed to connect to ESP32: Timed out waiting for packet header` | Board not in download mode, bad cable/power, wrong port | Hold **BOOT**, tap **EN/RESET**, release BOOT after upload starts; lower `UploadSpeed` to 115200; change cable/port |
| `Failed to connect to ESP8266` / `espcomm_sync failed` | GPIO0 not low at reset, wiring, wrong reset method, speed too high | GPIO0 low, GPIO15 low, GPIO2 and CH_PD high; try `--board-options baud=57600`; check `ResetMethod` |
| `espcomm_open failed` | Wrong port or port in use | Confirm `board list`; close other serial programs |
| `Could not open /dev/ttyUSB*` | CP210x/CH340 driver missing or permissions | Install driver; add user to `dialout`; reconnect |
| `LED_BUILTIN was not declared` | Generic ESP32 board does not define it | Use an explicit GPIO, e.g. `#define LED_PIN 2` |
| No `Serial` output on ESP32-S3/C3 native USB | USB CDC disabled in build | `--board-options CDCOnBoot=cdc`; on S3 set `USBMode=hwcdc`; TinyUSB upload `UploadMode=cdc` |
| Native USB port missing or upload fails | UART vs native USB mode mismatch | Try the UART connector; match `CDCOnBoot`/`USBMode`/`UploadMode`; lower `UploadSpeed` |
| ESP32-S3 boot loop with PSRAM module | Wrong PSRAM or flash mode | Set `PSRAM=opi` or use `esp32:esp32:esp32s3-octal`; match Flash mode/frequency |
| `Sketch too big` on ESP32 | Partition scheme app slot too small | Change `PartitionScheme` (`min_spiffs`, `huge_app`, etc.) |
| ESP32-CAM cannot upload at 921600 | Board default/electrical limits | Use `UploadSpeed=115200` |
| OTA upload: `port not found: <ip> network` | arduino-cli 1.6.0 cannot synthesize a network port from a manual IP | Use a discovered network port or call the bundled `espota.py` (see `third-party-boards.md`) |
| OTA transfer fails | No OTA partition, sketch lacks OTA support, wrong password/port | Flash serially once; use an OTA-capable flash map; port 3232 (ESP32) / 8266 (ESP8266) |
| ESP8266 monitor shows nothing or holds reset | DTR/RTS lines hold the board in reset | `monitor -c 115200,dtr=off,rts=off`; boot ROM logs at 74880 |

## CLI and environment

| Symptom | Cause | Fix |
| --- | --- | --- |
| `unknown command "board list"` | Subcommand was passed as one argument | Use separate args: `arduino-cli board list` (in zsh, do not rely on unquoted variables to word-split) |
| Wrong arduino-cli version | Multiple binaries on `PATH` | `which -a arduino-cli`; call `./bin/arduino-cli` explicitly |
| `exec format error` for a tool | Tool architecture mismatch | Set `ARDUINO_FORCE_TOOLS_ARCH=amd64` (or the correct arch) and reinstall the core |
| `--json` output cannot be parsed | Ports without boards omit `matching_boards` | Filter defensively: `.detected_ports[]? | select(.matching_boards // empty)` |
| Auto-detection script fails | `jq` missing or no recognized board | Install `jq`; otherwise pass `--fqbn` and `--port` explicitly |
| Config changes have no effect | Editing a file that is not active | Confirm the path via `config dump --verbose`; pass `--config-file` |
| Disk filling up | Download staging or build cache | `arduino-cli cache clean`; prune the OS build cache; never delete `directories.data` casually |

## Escalation checklist

Before asking for help or changing configuration, collect:

```bash
arduino-cli version
arduino-cli config dump --verbose
arduino-cli core list --json
arduino-cli board list --json
arduino-cli compile -b <FQBN> -v <sketch> 2>&1 | head -80
```

Include the exact FQBN, port, board model, and the first error (not the final summary).