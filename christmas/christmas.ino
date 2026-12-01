#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 10

CRGB leds[NUM_LEDS];

const CRGB XMAS_RED   = CRGB(255, 0, 0);
const CRGB XMAS_GREEN = CRGB(0, 180, 0);
const CRGB WARM_WHITE = CRGB(255, 147, 41);
const CRGB GOLD       = CRGB(255, 160, 0);

// Red/white/green candy-cane stripes that march along the strip
void candyCane() {
  static uint8_t offset = 0;
  EVERY_N_MILLISECONDS(120) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t band = ((i + offset) / 3) % 3;
    leds[i] = band == 0 ? XMAS_RED : band == 1 ? CRGB(CRGB::White) : XMAS_GREEN;
  }
}

// Classic old-fashioned bulbs: red, green, gold, blue, each gently twinkling
void classicBulbs() {
  const CRGB bulbs[] = { XMAS_RED, XMAS_GREEN, GOLD, CRGB(0, 40, 255) };
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t level = beatsin8(6 + (i % 7), 120, 255, 0, i * 37);
    leds[i] = bulbs[i % 4];
    leds[i].nscale8_video(level);
  }
}

// Warm white base with bright twinkling stars popping in and fading
void starryNight() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(CRGB(40, 22, 6), 20);
  }
  if (random8() < 60) {
    leds[random16(NUM_LEDS)] = CRGB::White;
  }
}

// Snowflakes drifting down the strip over a deep green background
void snowfall() {
  static uint8_t flakes[NUM_LEDS];
  EVERY_N_MILLISECONDS(90) {
    for (int i = NUM_LEDS - 1; i > 0; i--) flakes[i] = flakes[i - 1];
    flakes[0] = (random8() < 50) ? 255 : 0;
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = CRGB(0, 30, 0);
    leds[i] += CRGB(flakes[i], flakes[i], flakes[i]);
  }
}

// Red and green swapping halves with a gold sparkle on top
void festiveSparkle() {
  uint8_t mix = beatsin8(10);
  for (int i = 0; i < NUM_LEDS; i++) {
    CRGB a = (i % 2) ? XMAS_RED : XMAS_GREEN;
    CRGB b = (i % 2) ? XMAS_GREEN : XMAS_RED;
    leds[i] = blend(a, b, mix);
  }
  if (random8() < 120) leds[random16(NUM_LEDS)] = GOLD;
}

// Strip fills up like decorating a tree, then sparkles, then resets
void decorateTree() {
  static uint8_t filled = 0;
  static uint16_t holdFrames = 0;
  const CRGB baubles[] = { XMAS_RED, GOLD, CRGB::White, CRGB(0, 40, 255) };

  if (filled < NUM_LEDS) {
    EVERY_N_MILLISECONDS(80) { filled++; }
  } else if (++holdFrames > 180) {
    filled = 0;
    holdFrames = 0;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    if (i >= filled) leds[i] = CRGB::Black;
    else if (i % 4 == 0) leds[i] = baubles[(i / 4) % 4];
    else leds[i] = XMAS_GREEN;
  }
  if (filled == NUM_LEDS && random8() < 80) leds[random16(NUM_LEDS)] = CRGB::White;
}

typedef void (*Pattern)();
Pattern patterns[] = { candyCane, classicBulbs, starryNight, snowfall, festiveSparkle, decorateTree };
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
