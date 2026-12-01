#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 8

CRGB leds[NUM_LEDS];
uint8_t hue = 0;

// Rainbow that scrolls along the strip
void rainbowWave() {
  fill_rainbow(leds, NUM_LEDS, hue, 7);
}

// Random coloured twinkles that fade out
void confetti() {
  fadeToBlackBy(leds, NUM_LEDS, 20);
  leds[random16(NUM_LEDS)] += CHSV(hue + random8(64), 200, 255);
}

// Two dots bouncing past each other, leaving trails
void juggle() {
  fadeToBlackBy(leds, NUM_LEDS, 30);
  leds[beatsin16(13, 0, NUM_LEDS - 1)] |= CHSV(hue, 255, 255);
  leds[beatsin16(19, 0, NUM_LEDS - 1)] |= CHSV(hue + 128, 255, 255);
}

// Disco strobe: alternating pink/cyan blocks that swap on the beat
void discoStrobe() {
  static uint8_t flip = 0;
  EVERY_N_MILLISECONDS(150) { flip = !flip; }
  for (int i = 0; i < NUM_LEDS; i++) {
    bool even = ((i / 5) % 2) == flip;
    leds[i] = even ? CRGB(CRGB::DeepPink) : CRGB(CRGB::Cyan);
  }
}

// Pulsing pink heartbeat
void pinkPulse() {
  uint8_t level = beatsin8(40, 20, 255);
  fill_solid(leds, NUM_LEDS, CHSV(230, 255, level));
}

typedef void (*Pattern)();
Pattern patterns[] = { rainbowWave, confetti, juggle, discoStrobe, pinkPulse };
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
