#include <Arduino.h>
#line 1 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
/*
 * DS18B20 wiring check for ESP32-C6-DevKitC-1.
 *
 * Scans likely free header pins for a DS18B20 using the internal pull-up.
 * For GPIO10 it also checks whether an external 4.7k pull-up is present.
 *
 * This is a diagnostic sketch only; it is replaced by the main project
 * sketch after the wiring is confirmed.
 */

#include <AlashDS18B20.h>

static const uint8_t CANDIDATE_PINS[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 18, 19, 20, 21,
};

#line 17 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
int readLevel(uint8_t pin, uint8_t mode);
#line 23 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
void testPin(uint8_t pin);
#line 49 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
void checkGpio10ExternalPullup();
#line 73 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
void setup();
#line 90 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
void loop();
#line 17 "/mnt/virtual-machines/arduino/user/DS18B20_Check/DS18B20_Check.ino"
int readLevel(uint8_t pin, uint8_t mode) {
  pinMode(pin, mode);
  delay(3);
  return digitalRead(pin);
}

void testPin(uint8_t pin) {
  const int floating = readLevel(pin, INPUT);
  const int pulled = readLevel(pin, INPUT_PULLUP);

  Serial.printf("GPIO%u: INPUT=%d INPUT_PULLUP=%d", pin, floating, pulled);

  AlashDS18B20 sensor(pin);
  sensor.setLanguage(AlashDS18B20::LANG_EN);
  sensor.setPullup(true);

  const bool found = sensor.begin();
  Serial.printf("  found=%d count=%u", found, sensor.count());

  if (found) {
    Serial.printf("  temp=%.2f C", sensor.temperature(0));
  } else {
    Serial.print("  error=");
    Serial.print(sensor.errorText());
  }
  Serial.println();

  if (found) {
    sensor.diagnose(Serial);
  }
}

void checkGpio10ExternalPullup() {
  Serial.println();
  Serial.println("GPIO10 external-pull-up check (internal pull-up disabled):");

  const int floating = readLevel(10, INPUT);
  Serial.printf("  GPIO10 with INPUT (no internal pull-up): %d\n", floating);

  AlashDS18B20 sensor(10);
  sensor.setLanguage(AlashDS18B20::LANG_EN);
  sensor.setPullup(false);

  const bool found = sensor.begin();
  Serial.printf("  found without internal pull-up: %d, count=%u\n",
                found, sensor.count());

  if (found) {
    Serial.printf("  temp=%.2f C\n", sensor.temperature(0));
  } else {
    Serial.print("  error=");
    Serial.println(sensor.errorText());
    sensor.diagnose(Serial);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("DS18B20 wiring check");
  Serial.println("Scanning candidate GPIOs with the internal pull-up enabled...");

  for (uint8_t pin : CANDIDATE_PINS) {
    testPin(pin);
  }

  checkGpio10ExternalPullup();

  Serial.println();
  Serial.println("Scan complete. The main sketch expects DQ on GPIO10.");
}

void loop() {
  delay(1000);
}

