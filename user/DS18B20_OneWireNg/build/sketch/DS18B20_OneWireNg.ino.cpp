#include <Arduino.h>
#line 1 "/mnt/virtual-machines/arduino/user/DS18B20_OneWireNg/DS18B20_OneWireNg.ino"
#include <OneWireNg_CurrentPlatform.h>
#include <drivers/DSTherm.h>
#include <utils/Placeholder.h>

static constexpr uint8_t ONE_WIRE_PIN = 10;

OneWireNg_CurrentPlatform oneWire(ONE_WIRE_PIN, false);
DSTherm thermometer(oneWire);

#line 10 "/mnt/virtual-machines/arduino/user/DS18B20_OneWireNg/DS18B20_OneWireNg.ino"
void setup();
#line 47 "/mnt/virtual-machines/arduino/user/DS18B20_OneWireNg/DS18B20_OneWireNg.ino"
void loop();
#line 10 "/mnt/virtual-machines/arduino/user/DS18B20_OneWireNg/DS18B20_OneWireNg.ino"
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("OneWireNg + DSTherm test on GPIO10");

  OneWireNg::Id id;
  const OneWireNg::ErrorCode idResult = oneWire.readSingleId(id);
  Serial.printf("readSingleId: %d\n", static_cast<int>(idResult));

  if (idResult != OneWireNg::EC_SUCCESS) {
    Serial.println("No usable 1-Wire ID.");
    return;
  }

  Serial.print("ID:");
  for (uint8_t i = 0; i < sizeof(OneWireNg::Id); ++i) {
    Serial.printf(" %02X", id[i]);
  }
  Serial.println();

  const OneWireNg::ErrorCode convResult =
      thermometer.convertTemp(id, 750, false);
  Serial.printf("convertTemp: %d\n", static_cast<int>(convResult));

  Placeholder<DSTherm::Scratchpad> scratchpad;
  const OneWireNg::ErrorCode readResult =
      thermometer.readScratchpad(id, scratchpad);
  Serial.printf("readScratchpad: %d\n", static_cast<int>(readResult));

  if (readResult == OneWireNg::EC_SUCCESS) {
    Serial.printf("temperature: %ld.%03ld C\n",
                  scratchpad->getTemp() / 1000,
                  labs(scratchpad->getTemp() % 1000));
  }
}

void loop() {
  delay(1000);
}

