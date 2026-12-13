#include <Arduino.h>
#line 1 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
/*
 * GPIO10_Raw
 *
 * Reads the DS18B20 1-Wire line on GPIO10 without using OneWire,
 * DallasTemperature, or AlashDS18B20. The raw GPIO level, presence
 * pulse, scratchpad bytes, CRC result, and decoded temperature are
 * shown on the GME12864-77 OLED.
 *
 * This is a diagnostic sketch. It expects the normal 3-wire DS18B20
 * wiring: VDD=3.3V, GND=GND, DQ=GPIO10, 4.7k from DQ to 3.3V.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

static constexpr uint8_t SCREEN_WIDTH = 128;
static constexpr uint8_t SCREEN_HEIGHT = 64;
static constexpr uint8_t I2C_SDA = 23;
static constexpr uint8_t I2C_SCL = 22;
static constexpr uint8_t ONE_WIRE_PIN = 10;

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1, 100000, 100000);

struct Reading {
  bool idleHigh;
  bool presence;
  bool crcOk;
  uint8_t scratchpad[9];
  uint16_t raw;
  float temperatureC;
};

#line 34 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
bool i2cPresent(uint8_t address);
#line 39 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
bool startDisplay();
#line 57 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void drawCentered(const char *text, int16_t top);
#line 70 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void owLow();
#line 75 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void owRelease();
#line 79 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
bool owRead();
#line 83 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
bool owReset();
#line 95 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void owWriteBit(bool bit);
#line 112 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
bool owReadBit();
#line 124 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void owWriteByte(uint8_t value);
#line 130 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
uint8_t owReadByte();
#line 142 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
uint8_t crc8(const uint8_t *data, uint8_t length);
#line 163 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
Reading readSensor();
#line 196 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void showReading(const Reading &reading);
#line 233 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void setup();
#line 254 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
void loop();
#line 34 "/mnt/virtual-machines/arduino/user/GPIO10_Raw/GPIO10_Raw.ino"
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

// ---------------------------------------------------------------------------
// Minimal bit-banged 1-Wire master. No Dallas/OneWire library is used.
// ---------------------------------------------------------------------------

inline void owLow() {
  digitalWrite(ONE_WIRE_PIN, LOW);
  pinMode(ONE_WIRE_PIN, OUTPUT);
}

inline void owRelease() {
  pinMode(ONE_WIRE_PIN, INPUT);
}

inline bool owRead() {
  return digitalRead(ONE_WIRE_PIN) != 0;
}

bool owReset() {
  noInterrupts();
  owLow();
  delayMicroseconds(480);
  owRelease();
  delayMicroseconds(70);
  const bool presence = !owRead();
  interrupts();
  delayMicroseconds(410);
  return presence;
}

void owWriteBit(bool bit) {
  noInterrupts();
  owLow();

  if (bit) {
    delayMicroseconds(6);
    owRelease();
    interrupts();
    delayMicroseconds(64);
  } else {
    delayMicroseconds(60);
    owRelease();
    interrupts();
    delayMicroseconds(10);
  }
}

bool owReadBit() {
  noInterrupts();
  owLow();
  delayMicroseconds(3);
  owRelease();
  delayMicroseconds(10);
  const bool value = owRead();
  interrupts();
  delayMicroseconds(53);
  return value;
}

void owWriteByte(uint8_t value) {
  for (uint8_t bit = 0; bit < 8; ++bit) {
    owWriteBit(value & (1U << bit));
  }
}

uint8_t owReadByte() {
  uint8_t value = 0;

  for (uint8_t bit = 0; bit < 8; ++bit) {
    if (owReadBit()) {
      value |= (1U << bit);
    }
  }

  return value;
}

uint8_t crc8(const uint8_t *data, uint8_t length) {
  uint8_t crc = 0;

  while (length--) {
    uint8_t inByte = *data++;

    for (uint8_t bit = 0; bit < 8; ++bit) {
      const uint8_t mix = (crc ^ inByte) & 0x01;
      crc >>= 1;

      if (mix) {
        crc ^= 0x8C;
      }

      inByte >>= 1;
    }
  }

  return crc;
}

Reading readSensor() {
  Reading reading = {};
  owRelease();
  delayMicroseconds(10);
  reading.idleHigh = owRead();

  if (!owReset()) {
    return reading;
  }

  owWriteByte(0xCC);  // SKIP ROM (single sensor)
  owWriteByte(0x44);  // CONVERT T
  delay(750);         // 12-bit conversion

  if (!owReset()) {
    return reading;
  }

  reading.presence = true;
  owWriteByte(0xCC);  // SKIP ROM
  owWriteByte(0xBE);  // READ SCRATCHPAD

  for (uint8_t i = 0; i < 9; ++i) {
    reading.scratchpad[i] = owReadByte();
  }

  reading.crcOk = crc8(reading.scratchpad, 8) == reading.scratchpad[8];
  reading.raw = (static_cast<uint16_t>(reading.scratchpad[1]) << 8) |
                reading.scratchpad[0];
  reading.temperatureC = static_cast<int16_t>(reading.raw) / 16.0f;
  return reading;
}

void showReading(const Reading &reading) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextWrap(false);

  display.setTextSize(1);
  drawCentered("GPIO10 RAW 1-WIRE", 0);

  display.setTextSize(2);
  drawCentered(reading.idleHigh ? "HIGH" : "LOW", 10);

  display.setTextSize(1);

  if (!reading.presence) {
    drawCentered(reading.idleHigh ? "no presence" : "line clamped LOW", 32);
    drawCentered("check VDD / pull-up", 42);
    drawCentered(reading.idleHigh ? "bus idle HIGH" : "bus should be HIGH", 52);
  } else {
    char line[32];

    snprintf(line, sizeof(line), "presence: YES");
    drawCentered(line, 32);

    snprintf(line, sizeof(line), "raw: 0x%04X", reading.raw);
    drawCentered(line, 42);

    if (reading.crcOk) {
      snprintf(line, sizeof(line), "CRC OK  T=%.1fC", reading.temperatureC);
    } else {
      snprintf(line, sizeof(line), "CRC ERR T=--.-C");
    }
    drawCentered(line, 52);
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("GPIO10 raw 1-Wire check starting...");

  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  if (!startDisplay()) {
    Serial.println("Display not found at 0x3C or 0x3D.");
    for (;;) {
      delay(1000);
    }
  }

  pinMode(ONE_WIRE_PIN, INPUT);
}

void loop() {
  const Reading reading = readSensor();

  Serial.printf("idle=%s presence=%s raw=0x%04X crc=%s temp=%.2fC\n",
                reading.idleHigh ? "HIGH" : "LOW",
                reading.presence ? "YES" : "NO",
                reading.raw,
                reading.crcOk ? "OK" : "ERR",
                reading.temperatureC);

  Serial.print("scratchpad:");
  for (uint8_t i = 0; i < 9; ++i) {
    Serial.printf(" %02X", reading.scratchpad[i]);
  }
  Serial.println();

  showReading(reading);
  delay(1500);
}

