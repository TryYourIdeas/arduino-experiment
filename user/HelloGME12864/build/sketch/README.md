#line 1 "/mnt/virtual-machines/arduino/user/HelloGME12864/README.md"
# HelloGME12864 — DS18B20 temperature display

Shows the temperature from a Dallas DS18B20 sensor on a GME12864-77
128x64 OLED (SSD1315, 4-pin I2C breakout), using an ESP32-C6-WROOM-1 /
ESP32-C6-DevKitC-1.

## Wiring

### Display

| GME12864-77 | ESP32-C6-DevKitC-1 |
| --- | --- |
| GND | J1 pin 15 (GND) |
| VCC | J1 pin 1 (3V3) |
| SCL | J3 pin 6 (GPIO22) |
| SDA | J3 pin 5 (GPIO23) |

Power the display from **3.3 V**, not 5 V. The I2C address is normally
`0x3C`; the sketch also tries `0x3D`.

### DS18B20

| DS18B20 | ESP32-C6-DevKitC-1 |
| --- | --- |
| VDD | 3V3 |
| GND | GND |
| DQ | J1 pin 10 (GPIO10) |

Fit a **4.7 kΩ resistor between DQ and 3V3**. For a waterproof probe the
usual colours are red = VDD, black = GND, yellow/white = DQ; verify your
probe before powering it.

The sketch uses **3-wire powered mode** and reads the sensor every 2 seconds.
If no sensor responds, the display shows `--.- C` / `sensor error` and the
serial monitor prints the diagnostic reason.

## Libraries

- Adafruit SH110X
- Adafruit GFX Library
- Adafruit BusIO
- AlashDS18B20

`AlashDS18B20` is self-contained and works with the ESP32-C6 core. The
OneWire 2.3.8 + DallasTemperature combination does not compile with ESP32
core 4.0.0 for the C6 because of changed GPIO register types.

Install the libraries with:

```bash
./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml \
  lib install "Adafruit SH110X" "Adafruit GFX Library" "Adafruit BusIO" "AlashDS18B20"
```

## Display controller note

This GME12864-77 is an SSD1315 panel with the SH1106-compatible 132-column
RAM layout. The SSD1306 init sequence produced random pixels; the sketch
uses `Adafruit_SH110X` with its 2-column RAM offset instead.

The sketch also turns off the DevKitC-1 addressable RGB LED on GPIO8 at
startup. The separate 3.3 V power LED is hardwired and remains on whenever
the board is powered.

## Compile

```bash
./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml \
  compile -b esp32:esp32:esp32c6 \
  --build-path /mnt/virtual-machines/arduino/user/HelloGME12864/build \
  /mnt/virtual-machines/arduino/user/HelloGME12864
```

## Upload

Replace `/dev/ttyUSB0` with the port for the board:

```bash
./bin/arduino-cli --config-file /mnt/virtual-machines/arduino/expressif/arduino-cli.yaml \
  upload -p /dev/ttyUSB0 -b esp32:esp32:esp32c6 \
  --board-options UploadSpeed=115200 \
  --input-dir /mnt/virtual-machines/arduino/user/HelloGME12864/build \
  /mnt/virtual-machines/arduino/user/HelloGME12864
```

The CH340 bridge on this board failed at the default 921600 baud during
testing; 115200 worked reliably.

Open the serial monitor at 115200 baud to see the display and sensor
diagnostics.
