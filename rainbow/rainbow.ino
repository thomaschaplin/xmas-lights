#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 10

CRGB leds[NUM_LEDS];
uint8_t hue = 0;

// Full rainbow spread across the strip, flowing along
void flowingRainbow() {
  fill_rainbow(leds, NUM_LEDS, hue, 255 / NUM_LEDS);
}

// Flowing rainbow with white glitter sprinkled on top
void rainbowGlitter() {
  fill_rainbow(leds, NUM_LEDS, hue, 255 / NUM_LEDS);
  if (random8() < 80) leds[random16(NUM_LEDS)] += CRGB::White;
}

// Whole strip glides through every colour together
void colourCycle() {
  fill_solid(leds, NUM_LEDS, CHSV(hue, 255, 255));
}

// Tight, repeating rainbow bands that ripple back and forth
void rainbowRipple() {
  int8_t sway = beatsin8(8, 0, 60) - 30;
  fill_rainbow(leds, NUM_LEDS, hue + sway * 4, 20);
}

// Rainbow that paints itself on light by light, then wipes off
void rainbowWipe() {
  static uint8_t pos = 0;
  static bool filling = true;
  EVERY_N_MILLISECONDS(40) {
    if (filling) {
      leds[pos] = CHSV(pos * (255 / NUM_LEDS) + hue, 255, 255);
    } else {
      leds[pos] = CRGB::Black;
    }
    if (++pos >= NUM_LEDS) {
      pos = 0;
      filling = !filling;
    }
  }
}

// Rainbow from the middle outwards, like a ripple in a pond
void rainbowBurst() {
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t dist = abs(i - NUM_LEDS / 2);
    leds[i] = CHSV(hue - dist * 10, 255, 255);
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { flowingRainbow, rainbowGlitter, colourCycle, rainbowRipple, rainbowWipe, rainbowBurst };
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
uint8_t current = 0;

void setup() {
  delay(3000);
  FastLED.addLeds<CHIPSET, DATA_PIN>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
}

void loop() {
  patterns[current]();
  FastLED.show();
  FastLED.delay(1000 / 60);

  EVERY_N_MILLISECONDS(20) { hue++; }
  EVERY_N_SECONDS(MODE_SECONDS) { current = (current + 1) % NUM_PATTERNS; }
}
