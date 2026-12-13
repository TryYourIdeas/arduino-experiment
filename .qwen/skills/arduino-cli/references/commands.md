# arduino-cli command reference

Verified against arduino-cli 1.6.0. Run `arduino-cli <command> --help` for the exact flags of the installed version.

## Global flags

Available on every command:

| Flag | Meaning |
| --- | --- |
| `--config-file <path>` | Use a specific config file |
| `--config-dir <path>` | Directory to search for the config file |
| `--additional-urls <urls>` | Comma-separated Boards Manager index URLs |
| `--json` | Machine-readable output |
| `--log` / `--log-file <path>` / `--log-format text\|json` | Logging controls |
| `--log-level trace\|debug\|info\|warn\|error` | Log verbosity |
| `--no-color` | Disable ANSI colors |

## Command map

| Area | Commands |
| --- | --- |
| Setup | `config`, `version`, `update`, `upgrade`, `outdated`, `cache clean`, `completion` |
| Boards | `board attach`, `board details`, `board list`, `board listall`, `board search` |
| Cores | `core download`, `core install`, `core list`, `core search`, `core uninstall`, `core update-index`, `core upgrade` |
| Libraries | `lib deps`, `lib download`, `lib examples`, `lib install`, `lib list`, `lib search`, `lib uninstall`, `lib update-index`, `lib upgrade` |
| Sketches | `sketch new`, `sketch archive`, `profile create`, `profile lib add`, `profile lib remove`, `profile set-default` |
| Build/deploy | `compile`, `upload`, `monitor`, `burn-bootloader`, `debug`, `debug check` |
| Service | `daemon` (gRPC server, default metrics on `:9090`) |

## config

```bash
arduino-cli config init [--dest-dir DIR | --dest-file FILE] [--overwrite]
arduino-cli config dump [--verbose]
arduino-cli config get <key>
arduino-cli config set <key> <value> [value...]
arduino-cli config add <key> <value> [value...]
arduino-cli config remove <key> <value> [value...]
arduino-cli config delete <key>
```

Examples:

```bash
arduino-cli config set logging.level trace
arduino-cli config set sketch.always_export_binaries true
arduino-cli config add board_manager.additional_urls https://example.com/package_index.json
arduino-cli config dump --json
```

## board

```bash
arduino-cli board list [--discovery-timeout 2s] [--watch] [--json]
arduino-cli board listall [boardname] [--show-hidden] [--json]
arduino-cli board search [boardname] [--show-hidden] [--json]
arduino-cli board details -b <FQBN> [--full] [--list-programmers] [--show-properties]
arduino-cli board attach [-p PORT] [-b FQBN] [-P PROGRAMMER] [--board-options k=v] [sketch]
```

`board attach` persists defaults into `<sketch>/sketch.yaml`:

```yaml
default_fqbn: arduino:avr:uno
default_port: /dev/ttyACM0
```

`board list --json` shape:

```json
{
  "detected_ports": [
    {
      "port": {
        "address": "/dev/ttyACM0",
        "label": "/dev/ttyACM0",
        "protocol": "serial",
        "protocol_label": "Serial Port",
        "properties": {}
      },
      "matching_boards": [
        { "name": "Arduino UNO", "fqbn": "arduino:avr:uno" }
      ]
    }
  ]
}
```

Unrecognized ports omit `matching_boards`; filter those out in scripts.

## core

```bash
arduino-cli core update-index [--additional-urls URL]
arduino-cli core search <term> [--all] [--json]
arduino-cli core install PACKAGER:ARCH[@VERSION]... [--no-overwrite]
arduino-cli core download PACKAGER:ARCH[@VERSION]...
arduino-cli core list [--json]
arduino-cli core upgrade [PACKAGER:ARCH]...
arduino-cli core uninstall PACKAGER:ARCH...
```

Install the architecture from the Core column of `board list`, e.g. `arduino:avr`, `arduino:samd`, `esp32:esp32`.

## lib

```bash
arduino-cli lib update-index
arduino-cli lib search [terms...] [--names] [--json]
arduino-cli lib install LIBRARY[@VERSION]... [--no-deps] [--no-overwrite]
arduino-cli lib download LIBRARY[@VERSION]...
arduino-cli lib list [--json]
arduino-cli lib deps LIBRARY[@VERSION]...
arduino-cli lib examples [LIBRARY] [-b FQBN]
arduino-cli lib upgrade [LIBRARY]...
arduino-cli lib uninstall LIBRARY...
```

Search qualifiers: `name=`, `name:`, `author=`, `maintainer=`, `provides:`, `category=`, `dependencies:`, `version=`, `license=`, `website=`. Quote values containing spaces.

Unsafe installs (development only; require `library.enable_unsafe_install: true`):

```bash
arduino-cli lib install --git-url https://github.com/arduino-libraries/ArduinoBLE.git
arduino-cli lib install --zip-path /path/to/Library.zip
```

## sketch and profile

```bash
arduino-cli sketch new <Name> [--overwrite]
arduino-cli sketch archive <sketchPath> [archivePath] [--include-build-dir] [--overwrite]

arduino-cli profile create -m <profile> -b <FQBN> [--set-default] [sketchPath]
arduino-cli profile lib add LIBRARY[@VERSION]... -m <profile> [--sketch-path DIR]
arduino-cli profile lib remove LIBRARY... -m <profile> [--sketch-path DIR]
arduino-cli profile set-default <profile> [--sketch-path DIR]
```

Profiles are stored in the sketch's `sketch.yaml`; select one at build time with `compile -m <profile>`.

## compile

```bash
arduino-cli compile [-b FQBN] [sketchPath] [flags]
```

| Flag | Meaning |
| --- | --- |
| `-b, --fqbn` | Board FQBN |
| `-p, --port` | Port used when `-u` is also set |
| `-u, --upload` | Upload immediately after compiling |
| `-t, --verify` | Verify after upload |
| `-e, --export-binaries` | Copy binaries into the sketch folder |
| `--output-dir` | Destination for build artifacts |
| `--build-path` | Reusable build directory |
| `--build-property` | Override a build property; repeatable |
| `--board-options` | Board options, e.g. `cpu=atmega328old` |
| `-m, --profile` | Build profile from `sketch.yaml` |
| `-j, --jobs` | Parallel jobs; 0 = all cores |
| `--warnings` | `none`, `default`, `more`, `all` |
| `--clean` | Ignore cached build output |
| `--only-compilation-database` | Emit `compile_commands.json` only |
| `--show-properties[=expanded\|unexpanded]` | Print build properties |
| `--preprocess` | Print preprocessed code instead of compiling |
| `-P, --programmer` | Programmer for upload |
| `-l, --protocol` | Upload protocol |
| `-v`, `-q` | Verbose or quiet |
| `--libraries DIR` / `--library DIR` | Extra library search paths |

Examples:

```bash
arduino-cli compile -b arduino:avr:uno Blink
arduino-cli compile -b arduino:avr:uno --warnings all -e Blink
arduino-cli compile -b arduino:avr:uno --build-property "build.extra_flags=-DDEBUG=1" Blink
arduino-cli compile -b arduino:avr:uno --only-compilation-database Blink
arduino-cli compile -b arduino:avr:uno -p /dev/ttyACM0 -u Blink
```

Default build output lands in the OS temp directory unless `--build-path`, `--output-dir`, or `--export-binaries` is used. Exported artifacts appear under `<sketch>/build/<packager>.<arch>.<board>/`.

## upload

```bash
arduino-cli upload [-p PORT] [-b FQBN] [sketchPath] [flags]
```

| Flag | Meaning |
| --- | --- |
| `-p, --port` | Serial port or network address |
| `-b, --fqbn` | Board FQBN |
| `-i, --input-file` | Specific binary to upload |
| `--input-dir` | Directory containing binaries |
| `--build-path` | Build directory from a previous `compile` |
| `-t, --verify` | Verify after writing |
| `-P, --programmer` | External programmer |
| `-l, --protocol` | Port protocol |
| `--board-options` | Board menu options, e.g. `UploadSpeed=115200` |
| `-F, --upload-field` | Required upload field, e.g. `password=abc` |
| `--upload-property` | Override an upload property |

Upload does not compile. If the sketch contains `default_fqbn`/`default_port` in `sketch.yaml`, those flags may be omitted.

## monitor

```bash
arduino-cli monitor -p <PORT> [-b FQBN] [-c CONFIG] [flags]
```

| Flag | Meaning |
| --- | --- |
| `-c, --config` | `<ID>=<value>[,<ID>=<value>]`; bare number sets baud rate |
| `--describe` | Show settings and allowed values without opening the port |
| `--timestamp` | Prefix each line with a timestamp |
| `--raw` | Raw, unbuffered terminal mode |
| `-q, --quiet` | Only monitor input/output |
| `-l, --protocol` | Port protocol |

Examples:

```bash
arduino-cli monitor -p /dev/ttyACM0 -b arduino:avr:uno -c 115200
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600,parity=none,dtr=on
timeout 10 arduino-cli monitor -p /dev/ttyACM0 -c 115200 -q
```

## debug and burn-bootloader

```bash
arduino-cli debug check -b <FQBN> -P <PROGRAMMER>
arduino-cli debug -b <FQBN> -P <PROGRAMMER> [--info] [--interpreter console|mi|mi2] [sketch]
arduino-cli burn-bootloader -b <FQBN> -P <PROGRAMMER> [-p PORT]
```

Debugging requires a board/programmer combination that supports it; `debug check` reports support.

## Third-party boards (ESP32 / ESP8266)

```bash
# Add indexes once
arduino-cli config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json \
  https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32 esp8266:esp8266

# ESP32
arduino-cli compile -b esp32:esp32:esp32 Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 --board-options UploadSpeed=115200 Blink
arduino-cli compile -b esp32:esp32:esp32s3 --board-options CDCOnBoot=cdc Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp32:esp32:esp32 --board-options EraseFlash=all Blink

# ESP8266
arduino-cli compile -b esp8266:esp8266:nodemcuv2 Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 --board-options baud=57600 Blink
arduino-cli upload -p /dev/ttyUSB0 -b esp8266:esp8266:nodemcuv2 --board-options wipe=sdk Blink
```

Board options may also be appended to the FQBN: `esp32:esp32:esp32:UploadSpeed=115200,PartitionScheme=min_spiffs`. See `third-party-boards.md`.

## maintenance

```bash
arduino-cli update [--show-outdated]   # update core and library indexes
arduino-cli outdated [--json]          # list upgradable cores/libraries
arduino-cli upgrade                    # upgrade everything
arduino-cli cache clean                # clear download staging only
```

## daemon

```bash
arduino-cli daemon [--port 50051]
```

Starts the gRPC server used by the IDE and other tooling. Metrics are exposed by default at `http://localhost:9090/metrics` when enabled in config.