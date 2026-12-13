# AGENTS.md

## Project directory policy

This repository contains a project-local `arduino-cli` (`./bin/arduino-cli`, currently 1.6.0). Agents and contributors MUST follow these rules.

### User projects

- All sketches and user projects MUST live under `/mnt/virtual-machines/arduino/user/`.
- `user/` is the Arduino CLI sketchbook (`directories.user`).
- Create projects with:

  ```bash
  ./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/arduino-cli.yaml \
    sketch new /mnt/virtual-machines/arduino/user/<ProjectName>
  ```

- Do not put sketches in the repository root, `bin/`, `data/`, `downloads/`, `expressif/`, or `skills/`.

### Espressif downloads and toolchains

- Any Espressif, ESP32, or ESP8266 download MUST go under `/mnt/virtual-machines/arduino/expressif/`.
- Use the exact directory spelling `expressif` (not `espressif`).
- The dedicated config `expressif/arduino-cli.yaml` already routes all Espressif artifacts there:

  | Setting | Path |
  | --- | --- |
  | `directories.data` | `/mnt/virtual-machines/arduino/expressif/data` |
  | `directories.downloads` | `/mnt/virtual-machines/arduino/expressif/downloads` |
  | `directories.user` | `/mnt/virtual-machines/arduino/user` |

- Always pass the dedicated config for ESP32/ESP8266 commands:

  ```bash
  CFG=/mnt/virtual-machines/arduino/expressif/arduino-cli.yaml
  ./bin/arduino-cli --config-file "$CFG" core update-index
  ./bin/arduino-cli --config-file "$CFG" core install esp32:esp32
  ./bin/arduino-cli --config-file "$CFG" core install esp8266:esp8266
  ./bin/arduino-cli --config-file "$CFG" compile -b esp32:esp32:esp32 \
    /mnt/virtual-machines/arduino/user/<ProjectName>
  ```

- Do not install ESP32/ESP8266 cores into the default data directory, `data/`, `downloads/`, or `~/.arduino15`.
- Do not add Espressif package-index URLs to `arduino-cli.yaml`; they belong in `expressif/arduino-cli.yaml`.

### Non-Espressif boards

- AVR and other non-Espressif boards use the repository default config:

  ```bash
  ./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/arduino-cli.yaml \
    compile -b arduino:avr:uno /mnt/virtual-machines/arduino/user/<ProjectName>
  ```

- Keep their data and downloads in `data/` and `downloads/`.

## Testing and TDD

Unit tests and TDD are REQUIRED for new behavior that can be observed without
physical hardware. This includes features, bug fixes, refactors, and behavior
changes. Existing projects are migrated incrementally when they are next
modified.

### Required loop

1. Write one failing test for the next behavior.
2. Run it and confirm it fails for the expected reason.
3. Write the smallest implementation that makes it pass.
4. Run the test again and confirm it passes.
5. Refactor while the tests stay green.

If TDD is genuinely impractical, stop and ask the human partner before writing
implementation code. Record the reason and the hardware test plan in
`user/<Project>/README.md`.

### Test placement

- Pure logic MUST live in `user/<Project>/src/` and be covered by host tests in
  `user/<Project>/test/host/`.
- Hardware-facing code MUST have Unity tests in
  `user/<Project>/test/on_target/` or a documented hardware-in-the-loop plan.
- Test sketches MUST stay out of the production sketch build.
- Every project README MUST list the test commands and the hardware
  verification steps.

### Rules

- A successful compile is not a unit test.
- Host tests MUST NOT depend on Arduino APIs unless the API is mocked at the
  boundary (for example, with ArduinoFake).
- On-target tests use Unity. ESP-IDF components use a `test/` component with
  `REQUIRES unity`.
- Test one behavior per case; include boundary, error, timeout, and CRC cases
  where relevant.
- Do not claim tests pass without fresh command output. Use the
  `verification-before-completion` workflow.
- A change is not complete until the required tests pass and the project
  README test/HIL sections are current.
- Use the `unit-testing` skill in `/mnt/virtual-machines/arduino/skills` for
  test-layer decisions, examples, and ESP-IDF/Arduino commands.

## Verification

```bash
./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml \
  config dump --verbose
```

Expected: `data` and `downloads` resolve under `/mnt/virtual-machines/arduino/expressif/`, and `user` resolves to `/mnt/virtual-machines/arduino/user`.

```bash
find /mnt/virtual-machines/arduino/expressif -maxdepth 2 -type f | head
find /mnt/virtual-machines/arduino/user -maxdepth 1 -mindepth 1 -type d
```

## Skill
Search for available skills in the `/mnt/virtual-machines/arduino/skills` directory.

Use the `arduino-cli` skill for build, upload, monitor, and troubleshooting workflows. The directory rules above override any generic paths in that skill.

Use the `unit-testing` skill for host tests, on-target Unity tests, TDD, mocks,
and hardware-in-the-loop test plans.

## Documentation
Document the configuration (boards, sensors, pin connections), test commands,
and hardware verification steps for each project in each
`user/<project>/README.md` file.
