#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

// The whole strip slowly breathes between these two brightness levels
#define MIN_BRIGHTNESS 6
#define MAX_BRIGHTNESS 64
#define BREATHS_PER_MINUTE 5   // one dim-to-bright-to-dim cycle every 12 seconds

#define MODE_SECONDS 10

CRGB leds[NUM_LEDS];

// Festive greens, with gold, white and berry red for decoration
const CRGB PINE    = CRGB(0, 60, 10);
const CRGB HOLLY   = CRGB(0, 140, 30);
const CRGB EMERALD = CRGB(0, 200, 80);
const CRGB LIME    = CRGB(90, 255, 0);
const CRGB MINT    = CRGB(120, 255, 150);
const CRGB GOLD    = CRGB(255, 160, 0);
const CRGB SNOW    = CRGB(255, 255, 255);
const CRGB BERRY   = CRGB(200, 0, 0);

CRGBPalette16 greenPalette(
  PINE, HOLLY, EMERALD, LIME,
  EMERALD, HOLLY, PINE, MINT,
  HOLLY, EMERALD, LIME, EMERALD,
  PINE, HOLLY, MINT, EMERALD
);

uint8_t offset = 0;

// Shades of green gliding along the strip like a garland being hung
void evergreenFlow() {
  EVERY_N_MILLISECONDS(30) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = ColorFromPalette(greenPalette, i * 6 + offset, 255, LINEARBLEND);
  }
}

// A pine green tree with golden baubles twinkling on and off
void goldenBaubles() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(PINE, 10);
  }
  if (random8() < 40) {
    leds[random16(NUM_LEDS)] = GOLD;
  }
}

// Holly leaves in two greens with the odd red berry tucked in
void hollyAndBerries() {
  EVERY_N_MILLISECONDS(400) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t slot = (i + offset) % 7;
    if (slot == 0)      leds[i] = BERRY;
    else if (slot < 4)  leds[i] = HOLLY;
    else                leds[i] = EMERALD;
  }
}

// Bands of green marching down the strip
void garlandChase() {
  const CRGB bands[] = { PINE, HOLLY, EMERALD, LIME };
  EVERY_N_MILLISECONDS(120) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = bands[((i + offset) / 3) % 4];
  }
}

// Snowflakes drifting down over the pine branches
void snowOnPines() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(HOLLY, 25);
  }
  static uint8_t flakes[4] = { 0, 12, 25, 37 };
  EVERY_N_MILLISECONDS(90) {
    for (uint8_t f = 0; f < 4; f++) {
      flakes[f] = (flakes[f] + 1) % NUM_LEDS;
    }
  }
  for (uint8_t f = 0; f < 4; f++) {
    leds[flakes[f]] = SNOW;
  }
}

// The whole strip glowing, drifting between deep pine and bright lime
void emeraldGlow() {
  uint8_t mix = beatsin8(8);
  fill_solid(leds, NUM_LEDS, blend(PINE, LIME, mix));
}

typedef void (*Pattern)();
Pattern patterns[] = { evergreenFlow, goldenBaubles, hollyAndBerries, garlandChase, snowOnPines, emeraldGlow };
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
uint8_t current = 0;

void setup() {
  delay(3000);
  FastLED.addLeds<CHIPSET, DATA_PIN>(leds, NUM_LEDS);
  FastLED.setBrightness(MAX_BRIGHTNESS);
  random16_add_entropy(analogRead(A0));
  fill_solid(leds, NUM_LEDS, PINE);
}

void loop() {
  patterns[current]();

  // Slowly breathe the overall brightness up and down
  FastLED.setBrightness(beatsin8(BREATHS_PER_MINUTE, MIN_BRIGHTNESS, MAX_BRIGHTNESS));

  FastLED.show();
  FastLED.delay(1000 / 60);

  EVERY_N_SECONDS(MODE_SECONDS) { current = (current + 1) % NUM_PATTERNS; }
}
