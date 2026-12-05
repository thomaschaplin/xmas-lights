// The patterns from purple-parade/purple-parade.ino, wrapped in a namespace so their names
// don't clash with the other shows. If you change one, change the other to match.
namespace purpleParade {

// Purple palette: deep violet through to lavender and magenta
const CRGB DEEP_VIOLET = CRGB(60, 0, 140);
const CRGB PURPLE      = CRGB(128, 0, 255);
const CRGB LAVENDER    = CRGB(180, 120, 255);
const CRGB MAGENTA     = CRGB(255, 0, 200);

CRGBPalette16 purplePalette(
  DEEP_VIOLET, PURPLE, LAVENDER, MAGENTA,
  PURPLE, DEEP_VIOLET, CRGB(20, 0, 50), PURPLE,
  MAGENTA, LAVENDER, PURPLE, DEEP_VIOLET,
  CRGB(20, 0, 50), PURPLE, LAVENDER, MAGENTA
);

uint8_t offset = 0;

// Bands of purple shades marching along the strip like a parade
void marchingBands() {
  const CRGB bands[] = { DEEP_VIOLET, PURPLE, LAVENDER, MAGENTA };
  EVERY_N_MILLISECONDS(150) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = bands[((i + offset) / 4) % 4];
  }
}

// Smooth purple palette gliding down the strip
void purpleFlow() {
  EVERY_N_MILLISECONDS(25) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = ColorFromPalette(purplePalette, i * 5 + offset, 255, LINEARBLEND);
  }
}

// A line of lavender floats parading along with glowing trails
void floatParade() {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  EVERY_N_MILLISECONDS(60) { offset++; }
  for (uint8_t f = 0; f < 4; f++) {
    uint8_t pos = (offset + f * (NUM_LEDS / 4)) % NUM_LEDS;
    leds[pos] = (f % 2) ? LAVENDER : MAGENTA;
  }
  for (int i = 0; i < NUM_LEDS; i++) leds[i] += CRGB(6, 0, 14);
}

// Deep purple glow with lavender and magenta confetti thrown from the crowd
void confettiCrowd() {
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = leds[i].lerp8(DEEP_VIOLET, 12);
  }
  if (random8() < 90) {
    leds[random16(NUM_LEDS)] = random8() < 128 ? LAVENDER : MAGENTA;
  }
}

// The whole parade breathes between deep violet and bright magenta
void purpleBreathe() {
  uint8_t mix = beatsin8(12);
  fill_solid(leds, NUM_LEDS, blend(DEEP_VIOLET, MAGENTA, mix));
}

const Pattern list[] PROGMEM = { marchingBands, purpleFlow, floatParade, confettiCrowd, purpleBreathe };
}  // namespace purpleParade
