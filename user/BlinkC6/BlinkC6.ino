// ESP32-C6-DevKitC-1 onboard addressable RGB LED is on GPIO8.
// The ESP32-C6 Arduino variant maps RGB_BUILTIN to that LED.

struct ColorStep {
  const char *name;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

const ColorStep colors[] = {
  {"red",     RGB_BRIGHTNESS, 0,              0},
  {"green",   0,              RGB_BRIGHTNESS, 0},
  {"blue",    0,              0,              RGB_BRIGHTNESS},
  {"yellow",  RGB_BRIGHTNESS, RGB_BRIGHTNESS, 0},
  {"cyan",    0,              RGB_BRIGHTNESS, RGB_BRIGHTNESS},
  {"magenta", RGB_BRIGHTNESS, 0,              RGB_BRIGHTNESS},
  {"white",   RGB_BRIGHTNESS, RGB_BRIGHTNESS, RGB_BRIGHTNESS},
};

const size_t colorCount = sizeof(colors) / sizeof(colors[0]);

void setup() {
  Serial.begin(115200);
  rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
}

void loop() {
  for (size_t i = 0; i < colorCount; i++) {
    rgbLedWrite(RGB_BUILTIN, colors[i].red, colors[i].green, colors[i].blue);
    Serial.print("color: ");
    Serial.println(colors[i].name);
    delay(700);
  }
}