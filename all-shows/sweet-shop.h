// The patterns from sweet-shop/sweet-shop.ino, wrapped in a namespace so their names
// don't clash with the other shows. If you change one, change the other to match.
namespace sweetShop {
// Pastel sweets
const CRGB BUBBLEGUM = CRGB(255, 90, 150);
const CRGB MINT      = CRGB(90, 255, 150);
const CRGB LEMON     = CRGB(255, 210, 60);
const CRGB LILAC     = CRGB(170, 110, 255);
const CRGB SWEETS[] = { BUBBLEGUM, MINT, LEMON, LILAC };

uint8_t offset = 0;

// Candy stripes in all four flavours, with a white wrapper line between each, rolling along
void candyStripes() {
  EVERY_N_MILLISECONDS(140) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t p = (i + offset) % 16;
    leds[i] = (p % 4 == 3) ? CRGB(180, 180, 180) : SWEETS[p / 4];
  }
}

// Bonbons popping: a sweet appears bright, then softens and fades away
void bonbonPops() {
  fadeToBlackBy(leds, NUM_LEDS, 10);
  if (random8() < 35) {
    uint8_t i = random8(1, NUM_LEDS - 1);
    CRGB c = SWEETS[random8(4)];
    leds[i] = c;
    leds[i - 1] += c.scale8(70);
    leds[i + 1] += c.scale8(70);
  }
}

// Pick 'n' mix: a jar of mixed sweets, slowly being shuffled around
void pickNMix() {
  // Fill the jar afresh whenever this pattern comes back round
  static uint32_t lastCalled = 0;
  uint32_t now = millis();
  if (lastCalled == 0 || now - lastCalled > 200) {
    for (int i = 0; i < NUM_LEDS; i++) leds[i] = SWEETS[random8(4)];
  }
  lastCalled = now;
  EVERY_N_MILLISECONDS(120) {
    uint8_t a = random8(NUM_LEDS);
    uint8_t b = (a + 1 + random8(3)) % NUM_LEDS;
    CRGB keep = leds[a];
    leds[a] = leds[b];
    leds[b] = keep;
  }
}

// The flavours melting smoothly into one another as they swirl along
void pastelSwirl() {
  EVERY_N_MILLISECONDS(25) { offset++; }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t pos = i * 10 + offset * 2;       // 0-255 across all four flavours
    uint8_t which = pos / 64;
    uint8_t mix = (pos % 64) * 4;
    leds[i] = blend(SWEETS[which], SWEETS[(which + 1) % 4], mix);
  }
}

const Pattern list[] PROGMEM = { candyStripes, bonbonPops, pickNMix, pastelSwirl };
}  // namespace sweetShop
