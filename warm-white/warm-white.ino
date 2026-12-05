#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 15

CRGB leds[NUM_LEDS];

// The colour of an old-fashioned incandescent bulb
const CRGB WARM_WHITE = CRGB(255, 147, 41);

// Every bulb glows gently at its own pace, so the tree looks alive without anything moving
void gentleTwinkle() {
  uint16_t t = millis() / 8;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t speed = 2 + (i * 7) % 3;
    uint8_t level = 150 + scale8(sin8(t * speed / 2 + i * 73), 105);
    leds[i] = WARM_WHITE;
    leds[i].nscale8(level);
  }
}

// Steady warm white, with bulbs catching the light and sparkling for a moment
void sparkle() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(WARM_WHITE, 25);
  }
  if (random8() < 25) {
    leds[random8(NUM_LEDS)] = CRGB(255, 240, 200);
  }
}

// A string of old fairy lights: a few bulbs are dimmer than the rest, and one is a bit loose
void oldFairyLights() {
  static uint8_t loose = 17;
  EVERY_N_SECONDS(5) { loose = random8(NUM_LEDS); }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = WARM_WHITE;
    if (i % 7 == 3) leds[i].nscale8(120);
    if (i % 11 == 5) leds[i].nscale8(60);
  }
  if (random8() < 60) leds[loose].nscale8(random8(0, 120));
}

// The whole tree slowly breathing between soft and full glow
void slowGlow() {
  fill_solid(leds, NUM_LEDS, WARM_WHITE);
  fadeToBlackBy(leds, NUM_LEDS, beatsin8(6, 0, 110));
}

typedef void (*Pattern)();
Pattern patterns[] = { gentleTwinkle, sparkle, oldFairyLights, slowGlow };
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
uint8_t current = 0;

void setup() {
  delay(3000);
  FastLED.addLeds<CHIPSET, DATA_PIN>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  random16_add_entropy(analogRead(A0));
}

void loop() {
  patterns[current]();
  FastLED.show();
  FastLED.delay(1000 / 60);

  EVERY_N_SECONDS(MODE_SECONDS) { current = (current + 1) % NUM_PATTERNS; }
}
