// The patterns from bedtime/bedtime.ino, wrapped in a namespace so their names
// don't clash with the other shows. If you change one, change the other to match.
namespace bedtime {
// Starts at START_BRIGHTNESS and slowly dims to NIGHT_BRIGHTNESS over FADE_MINUTES,
// then stays as a faint glow until the board is restarted.
const uint8_t START_BRIGHTNESS = 40;
const uint8_t NIGHT_BRIGHTNESS = 4;
const uint8_t FADE_MINUTES = 30;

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

// How bright to be, given how long the lights have been on
uint8_t bedtimeBrightness() {
  const uint32_t fadeMs = FADE_MINUTES * 60000UL;
  uint32_t on = millis();
  if (on >= fadeMs) return NIGHT_BRIGHTNESS;
  return START_BRIGHTNESS - (uint32_t)(START_BRIGHTNESS - NIGHT_BRIGHTNESS) * on / fadeMs;
}

// Dims the lights over time, as the stand-alone sketch's loop() does
void tick() {
  FastLED.setBrightness(bedtimeBrightness());
  FastLED.setDither(0);   // dithering shimmers at very low brightness
}

const Pattern list[] PROGMEM = { moonlight, lullaby, sleepyStars };
}  // namespace bedtime
