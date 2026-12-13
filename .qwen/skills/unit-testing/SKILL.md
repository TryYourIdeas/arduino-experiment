---
name: unit-testing
description: Use when adding or changing ESP32/Arduino behavior and deciding how to verify it with host tests, Unity tests on target, ArduinoFake mocks, ESP-IDF test components, or hardware-in-the-loop checks.
---

# Unit Testing for ESP32 and Arduino

## Overview

Test behavior at the cheapest layer that can observe it. Pure logic runs on
the host; hardware-facing code runs on the ESP32 under Unity; visual, RF, and
analog behavior gets a documented hardware-in-the-loop (HIL) check. A compile
is a build check, not a unit test.

**REQUIRED SUB-SKILL:** Use `test-driven-development` for the red-green-refactor
loop before writing implementation code.

**REQUIRED BACKGROUND:** Use `verification-before-completion` before claiming
tests pass or work is complete.

**Build/upload:** Use the `arduino-cli` skill for ESP32/Arduino compile,
upload, and monitor commands.

## Choose the test layer

| Layer | Runs on | Use for | Typical command |
| --- | --- | --- | --- |
| Host | PC | pure calculations, parsers, CRC, formatting, state machines, pin maps | `g++ ...` |
| On-target Unity | ESP32-C6 | GPIO, I2C, 1-Wire, timers, display/sensor drivers, integration | `arduino-cli compile/upload` + serial |
| HIL / manual | board + hardware | display appearance, RF, analog accuracy, power, timing jitter | documented checklist |

Move logic toward the host. A `setup()`/`loop()` sketch should be a thin
adapter around testable modules, not the only place the logic exists.

## TDD loop for embedded work

1. Write one failing host test for the next pure behavior.
2. Run it and confirm it fails for the expected reason.
3. Write the smallest implementation that makes it pass.
4. Run the test again and confirm it passes.
5. Refactor with the test green.
6. Add an on-target Unity test for hardware-facing behavior.
7. Record what cannot be automated in the project README as a HIL plan.

If a behavior truly cannot be tested before implementation, stop and ask the
human partner. Do not call a manual observation a unit test.

## Host tests for Arduino/ESP32 logic

Keep the module free of `Arduino.h`. Put it in `user/<Project>/src/` and compile
the same source on the host and the target.

```cpp
// src/temperature.h
#pragma once
#include <stdint.h>

float rawToCelsius(int16_t raw);
```

```cpp
// src/temperature.cpp
#include "temperature.h"

float rawToCelsius(int16_t raw) {
  return static_cast<float>(raw) / 16.0f;
}
```

```cpp
// test/host/test_temperature.cpp
#include <cassert>
#include <cmath>
#include "temperature.h"

int main() {
  assert(std::fabs(rawToCelsius(400) - 25.0f) < 0.001f);
  assert(std::fabs(rawToCelsius(-16) + 1.0f) < 0.001f);
  assert(std::fabs(rawToCelsius(1) - 0.0625f) < 0.001f);
}
```

```bash
mkdir -p user/<Project>/build/host
g++ -std=c++17 -Wall -Wextra -Werror \
  -I user/<Project>/src \
  user/<Project>/test/host/test_temperature.cpp \
  user/<Project>/src/temperature.cpp \
  -o user/<Project>/build/host/test_temperature
user/<Project>/build/host/test_temperature
```

Use a tiny `CHECK`/`TEST` harness or a host test framework when the suite grows.
When Arduino APIs are unavoidable, use **ArduinoFake** to mock `digitalRead`,
`millis`, `Serial`, etc. Never mock the module under test; mock its boundaries.

Run the test before the implementation exists to see RED. A test that passes
immediately proves nothing.

## On-target Unity tests with ESP-IDF

ESP-IDF uses the Unity framework. Tests live in a component's `test/`
subdirectory:

```text
components/my_component/
  test/
    CMakeLists.txt
    test_my_component.c
```

```cmake
idf_component_register(SRC_DIRS "." INCLUDE_DIRS "." REQUIRES unity)
```

```c
#include "unity.h"
#include "my_component.h"

TEST_CASE("raw temperature converts to Celsius", "[my_component]")
{
    TEST_ASSERT_EQUAL_FLOAT(25.0f, raw_to_celsius(400));
}
```

Build and flash the test app with ESP-IDF installed:

```bash
cd test_app
idf.py set-target esp32c6
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

At the Unity menu, enter `*` to run all tests, a test index, or a tag such as
`[my_component]`. For multi-device or reset-stage tests, use
`TEST_CASE_MULTIPLE_DEVICES` and `TEST_CASE_MULTIPLE_STAGES`. Use CMock for
component mocks and `pytest-embedded` for CI.

## On-target Unity tests with Arduino CLI

The ESP32 Arduino core ships Unity, so a test sketch can include `<unity.h>`.
Keep it outside the production sketch, for example
`user/<Project>/test/on_target/`.

```cpp
#include <unity.h>
#include "temperature.h"

void test_raw_temperature(void) {
  TEST_ASSERT_EQUAL_FLOAT(25.0f, rawToCelsius(400));
}

void setup() {
  UNITY_BEGIN();
  RUN_TEST(test_raw_temperature);
  UNITY_END();
}

void loop() {}
```

Compile, upload, and monitor with the `arduino-cli` skill. Look for Unity's
`OK`/`FAIL` summary on the serial port. A test sketch must not be the production
sketch and must not be included in the main build.

For CI, `pytest-embedded-arduino-cli` can build, upload, and run such a Unity
test sketch using `arduino-cli`.

## What to cover

- Boundaries: min/max, negative, zero, `NAN`, overflow, rounding.
- Protocols: CRC, address matching, endianness, truncated/malformed frames.
- State machines: transitions, timeouts, retries, error recovery.
- Formatting: display strings, units, decimal places, fixed buffers.
- Pin maps: duplicate pins, strapping pins, input-only pins, bus conflicts.
- Hardware contracts: a fake bus/clock/sensor that implements the real interface.

Do not unit-test Arduino library internals, `delay()` duration, RF range, or
pixel appearance. Test the logic you own; verify the rest on target or with HIL.

## Hardware test plan

Every project README documents the test commands and a short HIL section:

```markdown
## Hardware verification
- Board/FQBN: esp32:esp32:esp32c6
- Wiring: sensor DQ -> GPIO10, 4.7k to 3V3
- Firmware: HelloGME12864
- Steps: reset, open serial at 115200, observe display
- Expected: temperature within +/-0.5 C of reference
- Observed:
- Date:
```

## Common mistakes

| Mistake | Fix |
| --- | --- |
| Treating a successful compile as a test | Compile proves the build; tests prove behavior |
| Writing tests after the implementation | Write the failing test first and watch it fail |
| Mocking the module under test | Mock its hardware/clock/bus boundaries |
| Only testing the happy path | Add invalid, boundary, timeout, and CRC cases |
| Testing `delay()` exactly | Inject a clock or test the state transition |
| Calling a manual display check a unit test | Record it as HIL; automate the formatting logic |
| Putting the test sketch in the production build | Keep it under `test/on_target/` |

## Quick checklist

- [ ] Failing test written and run before implementation.
- [ ] Host tests cover pure logic.
- [ ] On-target Unity test covers hardware-facing behavior.
- [ ] HIL steps documented in `README.md`.
- [ ] Full test command run; output captured.
- [ ] Production sketch compiles with `--warnings all`.
- [ ] README lists wiring, FQBN, test commands, and observed results.

## References

- [ESP-IDF Unit Testing](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/unit-tests.html)
- [Unity](https://www.throwtheswitch.org/unity)
- [ArduinoFake](https://github.com/FabioBatSilva/ArduinoFake)
- [pytest-embedded-arduino-cli](https://pypi.org/project/pytest-embedded-arduino-cli/)
- [Arduino CLI](https://arduino.github.io/arduino-cli/)
