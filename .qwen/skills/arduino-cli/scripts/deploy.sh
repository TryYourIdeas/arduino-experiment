#!/usr/bin/env bash
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: deploy.sh [options] [sketch-dir]

Compile and optionally upload an Arduino sketch with arduino-cli.

Options:
  -b, --fqbn FQBN       Board FQBN (auto-detected from `board list`)
  -p, --port PORT       Serial or network port (auto-detected)
  -c, --baud BAUD       Monitor baud rate (default 115200)
      --compile-only    Compile and export binaries; do not upload
      --monitor         Open the serial monitor after upload
      --verify          Verify the upload
      --warnings LEVEL  Compiler warnings: none|default|more|all (default default)
      --board-options LIST
                        Board menu options, e.g. UploadSpeed=115200,PartitionScheme=min_spiffs
      --config-file FILE
                        arduino-cli config file (default: ARDUINO_CONFIG_FILE or CLI default)
  -h, --help            Show this help

Environment:
  ARDUINO_CLI    Path to arduino-cli (default: ./bin/arduino-cli, then PATH)
  ARDUINO_FQBN   Default FQBN
  ARDUINO_PORT   Default port
  ARDUINO_CONFIG_FILE
                 Default config file passed via --config-file

Examples:
  deploy.sh Blink
  deploy.sh --compile-only Blink
  deploy.sh -b arduino:avr:uno -p /dev/ttyACM0 --monitor Blink
EOF
}

fqbn=${ARDUINO_FQBN:-}
port=${ARDUINO_PORT:-}
baud=115200
compile_only=0
monitor=0
verify=0
warnings=default
board_options=""
config_file=${ARDUINO_CONFIG_FILE:-}
sketch=""

while (($#)); do
  case "$1" in
    -b|--fqbn) fqbn=${2:?missing FQBN}; shift 2 ;;
    -p|--port) port=${2:?missing port}; shift 2 ;;
    -c|--baud) baud=${2:?missing baud}; shift 2 ;;
    --compile-only) compile_only=1; shift ;;
    --monitor) monitor=1; shift ;;
    --verify) verify=1; shift ;;
    --warnings) warnings=${2:?missing warning level}; shift 2 ;;
    --board-options) board_options=${2:?missing board options}; shift 2 ;;
    --config-file) config_file=${2:?missing config file}; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    --) shift; sketch=${1:-}; shift || true; break ;;
    -*) echo "deploy: unknown option $1" >&2; usage >&2; exit 2 ;;
    *)
      if [[ -n $sketch ]]; then
        echo "deploy: unexpected argument $1" >&2
        exit 2
      fi
      sketch=$1
      shift
      ;;
  esac
done
sketch=${sketch:-.}

if [[ -n ${ARDUINO_CLI:-} ]]; then
  cli=$ARDUINO_CLI
elif [[ -x ./bin/arduino-cli ]]; then
  cli=./bin/arduino-cli
else
  cli=$(command -v arduino-cli || true)
fi
if [[ -z $cli || ! -x $cli ]]; then
  echo "deploy: arduino-cli not found; set ARDUINO_CLI" >&2
  exit 127
fi
if [[ -n $config_file && ! -f $config_file ]]; then
  echo "deploy: config file not found: $config_file" >&2
  exit 2
fi

arduino=("$cli")
if [[ -n $config_file ]]; then
  arduino+=(--config-file "$config_file")
fi

if [[ ! -d $sketch ]]; then
  echo "deploy: sketch directory not found: $sketch" >&2
  exit 2
fi
if ! compgen -G "$sketch/*.ino" >/dev/null; then
  echo "deploy: no .ino file in $sketch" >&2
  exit 2
fi

detect_board() {
  if ! command -v jq >/dev/null; then
    echo "deploy: jq required for auto-detection; pass --fqbn/--port" >&2
    exit 2
  fi
  "${arduino[@]}" board list --json | jq -r '
    [.detected_ports[]? | select((.matching_boards // []) | length > 0)][0]
    | if . == null then empty else "\(.port.address)\t\(.matching_boards[0].fqbn)" end
  '
}

if [[ -z $fqbn || ( ( $compile_only -eq 0 || $monitor -eq 1 ) && -z $port ) ]]; then
  detected=$(detect_board)
  if [[ -z $detected ]]; then
    echo "deploy: no board with a recognized FQBN detected." >&2
    echo "deploy: pass --fqbn and --port, or inspect: ${arduino[*]} board list / ${arduino[*]} board listall <name>" >&2
    exit 3
  fi
  detected_port=${detected%%$'\t'*}
  detected_fqbn=${detected#*$'\t'}
  if [[ -z $fqbn ]]; then fqbn=$detected_fqbn; fi
  if [[ -z $port ]]; then port=$detected_port; fi
fi

printf 'deploy: cli=%s\n' "$cli"
if [[ -n $config_file ]]; then printf 'deploy: config=%s\n' "$config_file"; fi
printf 'deploy: sketch=%s\n' "$sketch"
printf 'deploy: fqbn=%s\n' "$fqbn"
if [[ -n $board_options ]]; then printf 'deploy: board-options=%s\n' "$board_options"; fi
if [[ -n $port ]]; then printf 'deploy: port=%s\n' "$port"; fi

args=(compile -b "$fqbn" --warnings "$warnings")
if [[ -n $board_options ]]; then args+=(--board-options "$board_options"); fi
if ((compile_only)); then
  args+=(--export-binaries)
elif ((verify)); then
  args+=(-p "$port" -u -t)
else
  args+=(-p "$port" -u)
fi
args+=("$sketch")

"${arduino[@]}" "${args[@]}"

if ((monitor)); then
  if [[ -z $port ]]; then
    echo "deploy: --monitor requires a port" >&2
    exit 2
  fi
  exec "${arduino[@]}" monitor -p "$port" -b "$fqbn" -c "$baud"
fi