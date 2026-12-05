#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 15

CRGB leds[NUM_LEDS];

const CRGB AURORA_GREEN = CRGB(0, 255, 90);
const CRGB AURORA_TEAL  = CRGB(0, 180, 200);
const CRGB AURORA_VIOLET = CRGB(140, 0, 255);
const CRGB NIGHT_SKY    = CRGB(0, 0, 6);

// 0 = green, 128 = teal, 255 = violet
CRGB auroraColour(uint8_t x) {
  if (x < 128) return blend(AURORA_GREEN, AURORA_TEAL, x * 2);
  return blend(AURORA_TEAL, AURORA_VIOLET, (x - 128) * 2);
}

// A few stars twinkling wherever the sky is dark
void addStars() {
  if (random8() < 30) {
    uint8_t i = random8(NUM_LEDS);
    if (leds[i].getLuma() < 30) leds[i] = CRGB(150, 150, 170);
  }
}

// Slow curtains of light drifting along the sky, made of three waves passing through each other
void curtains() {
  uint16_t t = millis() / 24;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t a = sin8(i * 8 + t);
    uint8_t b = sin8(i * 13 - t * 3 / 4);
    uint8_t c = sin8(i * 5 + t / 2 + 80);
    uint8_t bright = scale8(a, b);
    bright = qadd8(scale8(bright, bright), scale8(c, 60));
    CRGB target = auroraColour(sin8(i * 3 + t / 3));
    target.nscale8(bright);
    leds[i] = leds[i].lerp8(target + NIGHT_SKY, 30);
  }
  addStars();
}

// Broad green and violet bands sweeping slowly back and forth
void sweepingBands() {
  uint16_t t = millis() / 30;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t bright = sin8(i * 6 + sin8(t) / 2 + t);
    bright = scale8(bright, bright);
    CRGB target = auroraColour(sin8(t / 2 + i * 4));
    target.nscale8(bright);
    leds[i] = leds[i].lerp8(target + NIGHT_SKY, 40);
  }
  addStars();
}

// A dark starry sky with faint aurora glimmers coming and going
void starrySky() {
  uint16_t t = millis() / 40;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t glimmer = scale8(sin8(i * 11 + t), sin8(i * 7 - t * 2));
    glimmer = scale8(glimmer, glimmer) / 3;
    CRGB target = auroraColour(i * 5 + t / 2);
    target.nscale8(glimmer);
    leds[i] = leds[i].lerp8(target + NIGHT_SKY, 12);
  }
  if (random8() < 70) {
    uint8_t i = random8(NUM_LEDS);
    if (leds[i].getLuma() < 30) leds[i] = CRGB(200, 200, 230);
  }
}

// The aurora flaring up from the bottom of the tree and rippling to the top
void risingAurora() {
  uint16_t t = millis() / 10;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t bright = sin8(t - i * 9);
    bright = scale8(bright, bright);
    CRGB target = auroraColour(i * 5);
    target.nscale8(bright);
    leds[i] = leds[i].lerp8(target + NIGHT_SKY, 50);
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { curtains, sweepingBands, starrySky, risingAurora };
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
