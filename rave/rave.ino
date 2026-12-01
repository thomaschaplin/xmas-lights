#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 60
#define BPM 128
#define MODE_SECONDS 8

CRGB leds[NUM_LEDS];
uint8_t hue = 0;

// Milliseconds per beat at the chosen BPM
const uint16_t BEAT_MS = 60000UL / BPM;

// Whole strip flashes a new neon colour on every beat, then decays
void beatFlash() {
  EVERY_N_MILLISECONDS(BEAT_MS) {
    fill_solid(leds, NUM_LEDS, CHSV(random8(), 255, 255));
  }
  fadeToBlackBy(leds, NUM_LEDS, 25);
}

// Neon comets racing in from both ends and crashing in the middle
void laserChase() {
  fadeToBlackBy(leds, NUM_LEDS, 60);
  uint8_t pos = beat8(BPM) * (NUM_LEDS / 2) / 256;
  leds[pos] = CHSV(hue, 255, 255);
  leds[NUM_LEDS - 1 - pos] = CHSV(hue + 128, 255, 255);
}

// Rainbow ripping along at speed, pumping in brightness with the beat
void acidRainbow() {
  fill_rainbow(leds, NUM_LEDS, hue * 4, 12);
  uint8_t pump = beatsin8(BPM, 60, 255);
  nscale8_video(leds, NUM_LEDS, pump);
}

// Random neon segments popping on and off like a club light rig
void blockParty() {
  EVERY_N_MILLISECONDS(BEAT_MS / 2) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    for (uint8_t b = 0; b < 3; b++) {
      uint8_t start = random8(NUM_LEDS - 5);
      fill_solid(leds + start, 5, CHSV(random8(), 255, 255));
    }
  }
}

// Magenta and cyan sides swapping on every half-beat
void neonSplit() {
  bool flip = (millis() / (BEAT_MS / 2)) % 2;
  for (int i = 0; i < NUM_LEDS; i++) {
    bool left = i < NUM_LEDS / 2;
    leds[i] = (left != flip) ? CRGB(255, 0, 200) : CRGB(0, 255, 255);
  }
}

typedef void (*Pattern)();
Pattern patterns[] = { beatFlash, laserChase, acidRainbow, blockParty, neonSplit };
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
  FastLED.delay(1000 / 120);

  EVERY_N_MILLISECONDS(10) { hue++; }
  EVERY_N_SECONDS(MODE_SECONDS) { current = (current + 1) % NUM_PATTERNS; }
}
