// The patterns from rgb-test/rgb-test.ino, wrapped in a namespace so their names
// don't clash with the other shows. If you change one, change the other to match.
namespace rgbTest {

// The base colour walks all the way round the colour wheel once every
// 10 seconds (256 steps x 39 ms), so every pattern shows every colour.
uint8_t hue = 0;

// The classic test: wipe pure red, green, blue, then white along the strip.
// If red shows up as green, the strip expects a different colour order.
void primaryWipes() {
  const CRGB colours[] = { CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::White };
  // Start again from red whenever this pattern comes back round
  static uint32_t started = 0, lastCalled = 0;
  uint32_t now = millis();
  if (now - lastCalled > 200) started = now;
  lastCalled = now;

  uint16_t step = (now - started) / 40;   // one light every 40 ms
  uint8_t which = (step / NUM_LEDS) % 4;
  uint8_t pos = step % NUM_LEDS;
  CRGB previous = (step < NUM_LEDS) ? CRGB::Black : colours[(which + 3) % 4];
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i] = (i <= pos) ? colours[which] : previous;
  }
}

// Every light the same colour, gliding smoothly through the whole wheel
void wholeWheel() {
  fill_solid(leds, NUM_LEDS, CHSV(hue, 255, 255));
}

// A rainbow that breathes: it squeezes several rainbows onto the strip, then stretches to one
void breathingRainbow() {
  uint8_t spread = beatsin8(10, 2, 20);
  fill_rainbow(leds, NUM_LEDS, hue * 2, spread);
}

// The colour wheel cut into 10 solid steps that rotate round the strip
void colourSteps() {
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t step = i / 5;
    leds[i] = CHSV(hue + step * 25, 255, 255);
  }
}

// A comet that changes colour on every lap, with a glowing tail
void colourComet() {
  fadeToBlackBy(leds, NUM_LEDS, 35);
  static uint8_t pos = 0;
  EVERY_N_MILLISECONDS(25) { pos = (pos + 1) % NUM_LEDS; }
  leds[pos] = CHSV(hue, 255, 255);
  leds[(pos + NUM_LEDS / 2) % NUM_LEDS] = CHSV(hue + 128, 255, 255);
}

// Rainbow mirrored from the middle outwards, like a kaleidoscope
void kaleidoscope() {
  uint8_t mid = NUM_LEDS / 2;
  for (uint8_t i = 0; i < mid; i++) {
    CRGB c = CHSV(hue * 3 - i * 9, 255, 255);
    leds[mid + i] = c;
    leds[mid - 1 - i] = c;
  }
}

// Two colour waves rolling through each other, mixing into every shade
void plasma() {
  static uint16_t t = 0;
  t += 3;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t a = sin8(i * 9 + t);
    uint8_t b = sin8(i * 5 - t * 2);
    leds[i] = CHSV(hue + (a + b) / 2, 255, 255);
  }
}

// Each light picks a random colour, fades in and out, and is replaced by another
void colourConfetti() {
  fadeToBlackBy(leds, NUM_LEDS, 12);
  if (random8() < 100) {
    leds[random16(NUM_LEDS)] = CHSV(random8(), 255, 255);
  }
}

// Moves the shared hue on, as the stand-alone sketch's loop() does
void tick() {
  EVERY_N_MILLISECONDS(39) { hue++; }
}

const Pattern list[] PROGMEM = {
  primaryWipes, wholeWheel, breathingRainbow, colourSteps,
  colourComet, kaleidoscope, plasma, colourConfetti
};
}  // namespace rgbTest
