// The patterns from festive-green/festive-green.ino, wrapped in a namespace so their names
// don't clash with the other shows. If you change one, change the other to match.
namespace festiveGreen {

// The whole strip slowly breathes between these two brightness levels
const uint8_t MIN_BRIGHTNESS = 6;
const uint8_t MAX_BRIGHTNESS = 64;
const uint8_t BREATHS_PER_MINUTE = 5;   // one dim-to-bright-to-dim cycle every 12 seconds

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

// Slowly breathes the overall brightness up and down, as the stand-alone sketch's loop() does
void tick() {
  FastLED.setBrightness(beatsin8(BREATHS_PER_MINUTE, MIN_BRIGHTNESS, MAX_BRIGHTNESS));
}

const Pattern list[] PROGMEM = { evergreenFlow, goldenBaubles, hollyAndBerries, garlandChase, snowOnPines, emeraldGlow };
}  // namespace festiveGreen
