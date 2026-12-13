# Configuration reference

Sources: Arduino CLI 1.6.0 documentation (`/arduino-cli/configuration`) and `arduino-cli config dump`.

## Precedence

Highest wins:

1. Command-line flags
2. Environment variables
3. Configuration file
4. Built-in defaults

Unset options fall through to defaults.

## Which config file is used

Search order (first match wins; files are not merged):

1. `--config-file <path>`
2. `ARDUINO_CONFIG_FILE` environment variable
3. `ARDUINO_DIRECTORIES_DATA` environment variable: `<data-dir>/arduino-cli.yaml`

If none is set, the data directory defaults to the OS-specific location below, so the config is `~/.arduino15/arduino-cli.yaml` on Linux.

Always confirm with:

```bash
arduino-cli config dump --verbose
```

The log line `Using config file: ...` is the authoritative answer. A config file in the current working directory is not automatically selected.

## Default directories

| Key | Linux/Unix | Windows | macOS |
| --- | --- | --- | --- |
| `directories.data` | `$HOME/.arduino15` | `%LOCALAPPDATA%\Arduino15` | `~/Library/Arduino15` |
| `directories.user` | `$HOME/Arduino` | `Documents\Arduino` | `~/Documents/Arduino` |
| `directories.downloads` | `<data>/staging` | `<data>\staging` | `<data>/staging` |
| `build_cache.path` | `$XDG_CACHE_HOME/arduino` or `$HOME/.config/arduino` | `%LOCALAPPDATA%\arduino` | `~/Library/Caches/arduino` |

`directories.user` is the sketchbook: installed libraries go to `<user>/libraries`, manually installed platforms to `<user>/hardware`.

## Project-local setup

Keep tool data inside a repository by pointing the three directories at local paths:

```yaml
board_manager:
  additional_urls: []
directories:
  data: /path/to/project/data
  downloads: /path/to/project/downloads
  user: /path/to/project/user
```

Then either pass `--config-file ./arduino-cli.yaml` on each command or export:

```bash
export ARDUINO_CONFIG_FILE="$PWD/arduino-cli.yaml"
```

This is the layout used by this repository (`./data`, `./downloads`, `./user`, `./bin/arduino-cli`).

## Environment variables

Rule: prefix with `ARDUINO_`, replace dots with underscores, uppercase.

| Config key | Environment variable |
| --- | --- |
| `directories.data` | `ARDUINO_DIRECTORIES_DATA` |
| `directories.user` | `ARDUINO_DIRECTORIES_USER` |
| `directories.downloads` | `ARDUINO_DIRECTORIES_DOWNLOADS` |
| `board_manager.additional_urls` | `ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS` |
| `library.enable_unsafe_install` | `ARDUINO_LIBRARY_ENABLE_UNSAFE_INSTALL` |
| `sketch.always_export_binaries` | `ARDUINO_SKETCH_ALWAYS_EXPORT_BINARIES` |
| `logging.level` | `ARDUINO_LOGGING_LEVEL` |
| `logging.file` | `ARDUINO_LOGGING_FILE` |
| `logging.format` | `ARDUINO_LOGGING_FORMAT` |
| `network.proxy` | `ARDUINO_NETWORK_PROXY` |
| `network.connection_timeout` | `ARDUINO_NETWORK_CONNECTION_TIMEOUT` |
| `daemon.port` | `ARDUINO_DAEMON_PORT` |

`ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS` takes a space-separated list:

```bash
export ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS="https://arduino.esp8266.com/stable/package_esp8266com_index.json https://espressif.github.io/arduino-esp32/package_esp32_index.json"
```

Other recognized variables:

- `GITHUB_TOKEN`: sent only to GitHub Actions artifact download endpoints.
- `ARDUINO_FORCE_TOOLS_ARCH`: force a tools architecture such as `arm64` or `amd64`.

## Configuration keys

### board_manager

- `additional_urls` (list): third-party Boards Manager index URLs, including `file://` paths.
- `enable_unsafe_install` (bool): allow packages that fail checksum validation. Development only.

### directories

- `data`: indexes, installed platforms, and tools.
- `downloads`: staging area for downloaded archives.
- `user`: sketchbook; libraries in `libraries/`, third-party platforms in `hardware/`.
- `builtin.libraries`: bundled libraries with lowest priority.

### library

- `enable_unsafe_install` (bool): enables `lib install --git-url` and `--zip-path`.

### sketch

- `always_export_binaries` (bool): equivalent to always passing `--export-binaries`.

### build_cache

- `path`: build cache directory.
- `extra_paths` (list): additional precompiled artifact locations.
- `compilations_before_purge`: purge interval; `0` never purges (default 10).
- `ttl`: cache entry lifetime, Go duration format (default `720h`).

### logging

- `file`: log destination.
- `format`: `text` or `json`.
- `level`: `trace`, `debug`, `info`, `warn`, `error`, `fatal`, `panic`.

### network

- `proxy`: proxy URL.
- `connection_timeout`: Go duration; default `60s`, `0` waits forever.
- `cloud_api.skip_board_detection_calls`: skip Arduino Cloud lookups for unknown boards.

### output

- `no_color` (bool): disable ANSI colors.

### daemon

- `port`: gRPC port.

### metrics

- `enabled` (bool), `addr` (default `:9090`).

### locale

- POSIX language identifier, e.g. `it`, `it_IT`, `it_IT.UTF-8`.

### updater

- `enable_notification` (bool): notify about new arduino-cli releases.

## Managing the file

```bash
arduino-cli config init
arduino-cli config init --dest-file ./arduino-cli.yaml --overwrite
arduino-cli config set logging.level debug
arduino-cli config add board_manager.additional_urls https://example.com/package_index.json
arduino-cli config remove board_manager.additional_urls https://example.com/package_index.json
arduino-cli config delete logging
arduino-cli config get directories.data
arduino-cli config dump --json
```

`config init` writes the current effective configuration, so flags and environment variables active at that moment are persisted.

The configuration JSON schema is published alongside the docs as `configuration.schema.json`; it is explicitly marked unstable.

## Sketch-level configuration

`sketch.yaml` holds per-sketch defaults and profiles:

```yaml
default_fqbn: arduino:avr:uno
default_port: /dev/ttyACM0
default_programmer: ""

profiles:
  uno:
    fqbn: arduino:avr:uno
    platforms:
      - platform: arduino:avr (1.8.6)
    libraries:
      - Adafruit NeoPixel (1.12.0)
```

Manage it with `profile create`, `profile lib add`, `profile lib remove`, and `profile set-default`, or with `board attach` for the simple defaults. Then use `compile -m <profile>` (or rely on the default profile).

## Third-party cores

Persistent:

```bash
arduino-cli config add board_manager.additional_urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core update-index
```

Per-command:

```bash
arduino-cli core update-index --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
arduino-cli core install esp8266:esp8266 --additional-urls https://arduino.esp8266.com/stable/package_esp8266com_index.json
```

Passing `--additional-urls` replaces the config list for that command, so include every URL the command needs.

For ESP32/ESP8266 index URLs, FQBNs, board options, and OTA specifics, see `third-party-boards.md`.

## TOML alternative

The docs also show TOML syntax:

```toml
[board_manager]
additional_urls = [ "https://example.com/package_index.json" ]
```

Prefer YAML unless the project already standardizes on TOML; the default file name is `arduino-cli.yaml`.