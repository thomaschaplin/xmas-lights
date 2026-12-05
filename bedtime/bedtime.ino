#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

// Starts at START_BRIGHTNESS and slowly dims to NIGHT_BRIGHTNESS over FADE_MINUTES,
// then stays as a faint glow until the board is restarted.
#define START_BRIGHTNESS 40
#define NIGHT_BRIGHTNESS 4
#define FADE_MINUTES 30

#define MODE_SECONDS 20

CRGB leds[NUM_LEDS];

// Soft blue-white moonlight drifting slowly along the tree
void moonlight() {
  uint16_t t = millis() / 60;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t level = 60 + scale8(sin8(i * 6 + t), 150);
    leds[i] = CRGB(90, 110, 200);
    leds[i].nscale8(level);
  }
}

// A warm amber glow rocking gently back and forth, like a lullaby
void lullaby() {
  uint16_t t = millis() / 50;
  uint8_t sway = sin8(t);
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t level = 50 + scale8(sin8(i * 5 + sway), 170);
    leds[i] = CRGB(255, 110, 20);
    leds[i].nscale8(level);
  }
}

// A deep blue night with a few stars slowly fading in and out
void sleepyStars() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(CRGB(0, 0, 40), 4);
  }
  if (random8() < 4) {
    leds[random8(NUM_LEDS)] = CRGB(200, 200, 160);
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { moonlight, lullaby, sleepyStars };
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
uint8_t current = 0;

// How bright to be, given how long the lights have been on
uint8_t bedtimeBrightness() {
  const uint32_t fadeMs = FADE_MINUTES * 60000UL;
  uint32_t on = millis();
  if (on >= fadeMs) return NIGHT_BRIGHTNESS;
  return START_BRIGHTNESS - (uint32_t)(START_BRIGHTNESS - NIGHT_BRIGHTNESS) * on / fadeMs;
}

void setup() {
  delay(3000);
  FastLED.addLeds<CHIPSET, DATA_PIN>(leds, NUM_LEDS);
  FastLED.setBrightness(START_BRIGHTNESS);
  FastLED.setDither(0);   // dithering shimmers at very low brightness
  random16_add_entropy(analogRead(A0));
}

void loop() {
  patterns[current]();
  FastLED.setBrightness(bedtimeBrightness());
  FastLED.show();
  FastLED.delay(1000 / 30);   // a calm 30 frames a second is plenty

  EVERY_N_SECONDS(MODE_SECONDS) { current = (current + 1) % NUM_PATTERNS; }
}
