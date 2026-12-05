#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 15

CRGB leds[NUM_LEDS];

// How hot each light is. Light 0 is at the bottom of the tree, so the flames rise up it.
uint8_t heat[NUM_LEDS];

// The classic Fire2012 effect from FastLED's examples.
// cooling: how quickly flames die down as they rise (higher = shorter flames)
// sparking: how often new flames start at the bottom, out of 255
void fire(uint8_t cooling, uint8_t sparking) {
  for (int i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, ((cooling * 10) / NUM_LEDS) + 2));
  }
  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
  }
  if (random8() < sparking) {
    uint8_t y = random8(7);
    heat[y] = qadd8(heat[y], random8(160, 255));
  }
  for (int j = 0; j < NUM_LEDS; j++) {
    leds[j] = HeatColor(scale8(heat[j], 240));
  }
}

// A steady log fire with flames licking a third of the way up
void logFire()    { fire(55, 120); }

// Fresh logs on: tall, roaring flames
void roaringFire() { fire(35, 190); }

// The fire has burnt down to glowing embers, with the odd crackle of a spark
void embers() {
  uint16_t t = millis() / 16;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t glow = qadd8(sin8(t + i * 23) / 3, sin8(t * 2 / 3 - i * 41) / 3);
    leds[i] = leds[i].lerp8(CRGB(glow, glow / 6, 0), 40);
  }
  if (random8() < 6) {
    leds[random8(NUM_LEDS)] = CRGB(255, 200, 60);   // crackle
  }
}

// Firelight dancing on the walls: every light flickers warm amber, all at slightly different speeds
void fireglow() {
  uint16_t t = millis() / 4;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t flicker = qadd8(sin8(t + i * 71) / 2, sin8(t * 3 / 2 + i * 29) / 3);
    flicker = qadd8(flicker, random8(30));
    leds[i] = CRGB(255, 100, 10);
    leds[i].nscale8(qadd8(flicker, 70));
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { logFire, roaringFire, embers, fireglow };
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
