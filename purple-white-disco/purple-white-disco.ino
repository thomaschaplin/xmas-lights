#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 10
#define BPM 120

CRGB leds[NUM_LEDS];

// Purple and white palette
const CRGB DEEP_PURPLE = CRGB(40, 0, 90);
const CRGB PURPLE      = CRGB(128, 0, 255);
const CRGB LAVENDER    = CRGB(190, 140, 255);
const CRGB WHITE       = CRGB(255, 255, 255);

uint8_t offset = 0;

// Mirror ball: a purple floor with quick white glints that flash and fade
void mirrorBall() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(DEEP_PURPLE, 40);
  }
  if (random8() < 120) {
    leds[random16(NUM_LEDS)] = WHITE;
  }
}

// Purple and white blocks that swap places on every beat
void beatBlocks() {
  bool flip = (beat16(BPM) < 32768);
  for (int i = 0; i < NUM_LEDS; i++) {
    bool even = ((i / 5) % 2) == flip;
    leds[i] = even ? PURPLE : WHITE;
  }
}

// White dancers sliding back and forth across a purple floor
void dancers() {
  fadeToBlackBy(leds, NUM_LEDS, 60);
  for (int i = 0; i < NUM_LEDS; i++) leds[i] += CRGB(8, 0, 20);
  leds[beatsin16(BPM / 4, 0, NUM_LEDS - 1)] = WHITE;
  leds[beatsin16(BPM / 4, 0, NUM_LEDS - 1, 0, 32768)] = WHITE;
  leds[beatsin16(BPM / 3, 0, NUM_LEDS - 1)] |= LAVENDER;
}

// Smooth wave of purple fading to white and back, rolling along the strip
void purpleWhiteWave() {
  EVERY_N_MILLISECONDS(20) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t mix = sin8(i * 12 + offset * 3);
    mix = scale8(mix, mix);  // keep it mostly purple, with white peaks
    leds[i] = blend(PURPLE, WHITE, mix);
  }
}

// Purple pulse on the beat, with a short white flash on the first beat of every bar
void beatFlash() {
  uint16_t barPos = beat16(BPM / 4);       // one bar = 4 beats
  uint8_t beatPos = beat8(BPM);            // position inside the current beat
  uint8_t level = 255 - beatPos;           // bright on the beat, then decays
  if (barPos < 4096) {
    fill_solid(leds, NUM_LEDS, WHITE);
    fadeToBlackBy(leds, NUM_LEDS, 255 - level);
  } else {
    fill_solid(leds, NUM_LEDS, PURPLE);
    fadeToBlackBy(leds, NUM_LEDS, 255 - qadd8(level, 40));
  }
}

// White and lavender sparks fired out from the middle in time with the beat
void centreBurst() {
  fadeToBlackBy(leds, NUM_LEDS, 30);
  for (int i = 0; i < NUM_LEDS; i++) leds[i] += CRGB(4, 0, 10);
  uint8_t dist = scale8(beat8(BPM / 2), NUM_LEDS / 2);
  uint8_t mid = NUM_LEDS / 2;
  CRGB colour = (beat16(BPM / 4) < 32768) ? WHITE : LAVENDER;
  if (mid + dist < NUM_LEDS) leds[mid + dist] = colour;
  if (dist <= mid) leds[mid - dist] = colour;
}

typedef void (*Pattern)();
Pattern patterns[] = { mirrorBall, beatBlocks, dancers, purpleWhiteWave, beatFlash, centreBurst };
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
