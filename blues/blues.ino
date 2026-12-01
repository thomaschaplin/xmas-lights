#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 10

CRGB leds[NUM_LEDS];

// All the blues
const CRGB NAVY        = CRGB(0, 0, 60);
const CRGB MIDNIGHT    = CRGB(10, 10, 110);
const CRGB ROYAL_BLUE  = CRGB(20, 50, 255);
const CRGB OCEAN_BLUE  = CRGB(0, 90, 200);
const CRGB TEAL        = CRGB(0, 160, 160);
const CRGB AQUA        = CRGB(0, 220, 255);
const CRGB SKY_BLUE    = CRGB(90, 180, 255);
const CRGB ICE_BLUE    = CRGB(170, 230, 255);

const CRGB BLUES[] = { NAVY, MIDNIGHT, ROYAL_BLUE, OCEAN_BLUE, TEAL, AQUA, SKY_BLUE, ICE_BLUE };
const uint8_t NUM_BLUES = sizeof(BLUES) / sizeof(BLUES[0]);

CRGBPalette16 oceanPalette(
  NAVY, MIDNIGHT, OCEAN_BLUE, TEAL,
  AQUA, SKY_BLUE, OCEAN_BLUE, MIDNIGHT,
  NAVY, ROYAL_BLUE, OCEAN_BLUE, AQUA,
  ICE_BLUE, SKY_BLUE, TEAL, MIDNIGHT
);

CRGB randomBlue() { return BLUES[random8(NUM_BLUES)]; }

// Layered sine waves rolling like the ocean
void oceanWaves() {
  uint16_t t = millis() / 8;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t wave = sin8(i * 9 + t) / 2 + sin8(i * 4 - t / 2) / 2;
    leds[i] = ColorFromPalette(oceanPalette, wave, 255, LINEARBLEND);
  }
}

// Bubbles of light blue rising up from the deep
void deepSeaBubbles() {
  static uint8_t bubbles[NUM_LEDS];
  EVERY_N_MILLISECONDS(70) {
    for (int i = NUM_LEDS - 1; i > 0; i--) bubbles[i] = bubbles[i - 1];
    bubbles[0] = (random8() < 40) ? 255 : 0;
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = blend(NAVY, MIDNIGHT, beatsin8(10, 0, 255, 0, i * 5));
    leds[i] = blend(leds[i], AQUA, bubbles[i]);
  }
}

// Three blue comets bouncing past each other at different speeds
void cometJuggle() {
  fadeToBlackBy(leds, NUM_LEDS, 35);
  leds[beatsin16(11, 0, NUM_LEDS - 1)] |= ROYAL_BLUE;
  leds[beatsin16(17, 0, NUM_LEDS - 1)] |= AQUA;
  leds[beatsin16(23, 0, NUM_LEDS - 1)] |= ICE_BLUE;
}

// Funky blocks of different blues jumping to a beat
void blockShuffle() {
  EVERY_N_MILLISECONDS(250) {
    for (int b = 0; b < NUM_LEDS; b += 5) {
      CRGB c = randomBlue();
      for (int i = b; i < b + 5 && i < NUM_LEDS; i++) leds[i] = c;
    }
  }
}

// Ripples of sky blue spreading out from random spots on a navy sea
void ripples() {
  static int8_t centre = -1;
  static uint8_t radius = 0;
  static CRGB colour;
  fadeToBlackBy(leds, NUM_LEDS, 30);
  for (int i = 0; i < NUM_LEDS; i++) leds[i] |= NAVY;

  EVERY_N_MILLISECONDS(40) {
    if (centre < 0 || radius > 12) {
      centre = random8(NUM_LEDS);
      radius = 0;
      colour = randomBlue();
    } else {
      radius++;
    }
  }
  uint8_t level = 255 - radius * 20;
  if (centre - radius >= 0) leds[centre - radius] = colour.scale8(level);
  if (centre + radius < NUM_LEDS) leds[centre + radius] = colour.scale8(level);
}

// Pumping beat: every hit drops a new blue across the strip, then fades
void bluePump() {
  EVERY_N_MILLISECONDS(470) {
    fill_solid(leds, NUM_LEDS, randomBlue());
  }
  fadeToBlackBy(leds, NUM_LEDS, 18);
}

// Night sky: dark blue backdrop with icy stars twinkling
void icyTwinkle() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(MIDNIGHT, 18);
  }
  if (random8() < 70) {
    leds[random16(NUM_LEDS)] = random8() < 128 ? ICE_BLUE : SKY_BLUE;
  }
}

// Zig-zag: two halves of blue chase in opposite directions
void zigZag() {
  static uint8_t offset = 0;
  EVERY_N_MILLISECONDS(90) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t idx = (i < NUM_LEDS / 2) ? (i + offset) : (i - offset + 256);
    leds[i] = BLUES[(idx / 3) % NUM_BLUES];
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { oceanWaves, blockShuffle, cometJuggle, deepSeaBubbles, zigZag, ripples, bluePump, icyTwinkle };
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
