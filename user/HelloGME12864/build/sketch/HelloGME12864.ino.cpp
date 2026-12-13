#include <Arduino.h>
#line 1 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
/*
 * HelloGME12864
 *
 * ESP32-C6-WROOM-1 / ESP32-C6-DevKitC-1
 *   - GME12864-77 128x64 OLED (SSD1315, 4-pin I2C breakout)
 *   - Dallas DS18B20 temperature sensor on GPIO10
 *
 * Display wiring:
 *   Display GND -> J1 pin 15 (GND)
 *   Display VCC -> J1 pin 1  (3V3)   <-- 3.3 V only
 *   Display SCL -> J3 pin 6  (GPIO22)
 *   Display SDA -> J3 pin 5  (GPIO23)
 *
 * DS18B20 wiring (3-wire powered mode):
 *   VDD -> 3V3
 *   GND -> GND
 *   DQ  -> J1 pin 10 (GPIO10) with a 4.7k pull-up to 3V3
 *
 * The GME12864-77 is an SSD1315 panel with the SH1106-compatible
 * 132-column RAM layout, so Adafruit_SH110X is used instead of SSD1306.
 *
 * The sensor is read with OneWireNg + DSTherm, which supports the
 * ESP32-C6 GPIO registers.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <OneWireNg_CurrentPlatform.h>
#include <drivers/DSTherm.h>
#include <utils/Placeholder.h>

static constexpr uint8_t SCREEN_WIDTH = 128;
static constexpr uint8_t SCREEN_HEIGHT = 64;
static constexpr uint8_t I2C_SDA = 23;
static constexpr uint8_t I2C_SCL = 22;
static constexpr uint8_t ONE_WIRE_PIN = 10;
static constexpr uint32_t READ_INTERVAL_MS = 2000;

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1, 100000, 100000);
OneWireNg_CurrentPlatform oneWire(ONE_WIRE_PIN, false);
DSTherm thermometer(oneWire);

OneWireNg::Id sensorId;
bool sensorIdValid = false;
unsigned long lastReadMs = 0;

#line 48 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
bool i2cPresent(uint8_t address);
#line 53 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
bool startDisplay();
#line 71 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
void drawCentered(const char *text, int16_t top);
#line 80 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
void showId();
#line 88 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
bool readTemperature(float &temperatureC);
#line 114 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
void showTemperature(bool valid, float temperatureC);
#line 139 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
void setup();
#line 166 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
void loop();
#line 48 "/mnt/virtual-machines/arduino/user/HelloGME12864/HelloGME12864.ino"
bool i2cPresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool startDisplay() {
  const uint8_t addresses[] = {0x3C, 0x3D};

  for (uint8_t address : addresses) {
    if (!i2cPresent(address)) {
      continue;
    }

    Serial.printf("I2C device found at 0x%02X\n", address);
    if (display.begin(address, true)) {
      Serial.printf("SH110X-compatible display initialized at 0x%02X\n", address);
      return true;
    }
  }

  return false;
}

void drawCentered(const char *text, int16_t top) {
  int16_t x1, y1;
  uint16_t width, height;

  display.getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
  display.setCursor((SCREEN_WIDTH - width) / 2 - x1, top - y1);
  display.print(text);
}

void showId() {
  Serial.print("DS18B20 ID:");
  for (uint8_t i = 0; i < sizeof(OneWireNg::Id); ++i) {
    Serial.printf(" %02X", sensorId[i]);
  }
  Serial.println();
}

bool readTemperature(float &temperatureC) {
  if (!sensorIdValid) {
    if (oneWire.readSingleId(sensorId) != OneWireNg::EC_SUCCESS) {
      return false;
    }

    sensorIdValid = true;
    showId();
  }

  if (thermometer.convertTemp(sensorId, 750, false) != OneWireNg::EC_SUCCESS) {
    sensorIdValid = false;
    return false;
  }

  Placeholder<DSTherm::Scratchpad> scratchpad;
  if (thermometer.readScratchpad(sensorId, scratchpad) !=
      OneWireNg::EC_SUCCESS) {
    sensorIdValid = false;
    return false;
  }

  temperatureC = scratchpad->getTemp() / 1000.0f;
  return true;
}

void showTemperature(bool valid, float temperatureC) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextWrap(false);

  display.setTextSize(1);
  drawCentered("DS18B20", 2);

  if (!valid) {
    display.setTextSize(2);
    drawCentered("--.- C", 24);
    display.setTextSize(1);
    drawCentered("sensor error", 48);
  } else {
    char text[16];
    snprintf(text, sizeof(text), "%.1f C", temperatureC);
    display.setTextSize(2);
    drawCentered(text, 24);
    display.setTextSize(1);
    drawCentered("Temperature", 48);
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("HelloGME12864 + DS18B20 starting...");

  // Turn off the DevKitC-1 addressable RGB LED (GPIO8).
  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (!startDisplay()) {
    Serial.println("Display not found at 0x3C or 0x3D.");
    for (;;) {
      delay(1000);
    }
  }

  if (oneWire.readSingleId(sensorId) == OneWireNg::EC_SUCCESS) {
    sensorIdValid = true;
    showId();
  } else {
    Serial.println("No DS18B20 found on GPIO10 at startup.");
  }
}

void loop() {
  if (millis() - lastReadMs < READ_INTERVAL_MS) {
    delay(10);
    return;
  }
  lastReadMs = millis();

  float temperatureC = NAN;
  const bool valid = readTemperature(temperatureC);

  if (valid) {
    Serial.printf("Temperature: %.3f C\n", temperatureC);
  } else {
    Serial.println("DS18B20 read error");
  }

  showTemperature(valid, temperatureC);
}

