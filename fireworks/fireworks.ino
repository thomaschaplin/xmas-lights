#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

#define BRIGHTNESS 40
#define MODE_SECONDS 12

CRGB leds[NUM_LEDS];

// Light 0 is at the bottom of the tree, so rockets launch from there and climb.
// Positions are in 1/256ths of a light, so things can move smoothly between lights.

struct Rocket {
  int16_t pos;    // 0 = on the ground
  int16_t vel;    // per frame, slows as it climbs
  uint8_t hue;
  bool active;
};

struct Spark {
  int16_t pos;
  int16_t vel;
  uint8_t hue;
  uint8_t life;   // 255 = just burst, 0 = gone
};

const uint8_t MAX_ROCKETS = 3;
const uint8_t MAX_SPARKS = 20;
Rocket rockets[MAX_ROCKETS];
Spark sparks[MAX_SPARKS];

const CRGB ROCKET_COLOUR = CRGB(255, 180, 80);
const CRGB EMBER         = CRGB(255, 80, 0);
const CRGB GOLD          = CRGB(255, 170, 40);

// How each display behaves
struct Style {
  uint8_t launchChance;   // out of 255, each frame a rocket slot is free
  uint8_t rocketsAtOnce;
  uint8_t sparksPerBurst;
  uint8_t sparkDecay;     // how quickly sparks burn out
  int8_t gravity;         // how hard sparks fall back down
  bool crackle;           // flickering white glitter
  bool gold;              // gold willow sparks rather than a colour
};

// Puts a spark in the pool, replacing the faintest one if the pool is full
void addSpark(int16_t pos, int16_t vel, uint8_t hue) {
  uint8_t slot = 0;
  for (uint8_t i = 0; i < MAX_SPARKS; i++) {
    if (sparks[i].life < sparks[slot].life) slot = i;
  }
  sparks[slot] = { pos, vel, hue, 255 };
}

void burst(const Rocket &r, const Style &s) {
  for (uint8_t i = 0; i < s.sparksPerBurst; i++) {
    int16_t speed = random8(30, 140);
    addSpark(r.pos, (i & 1) ? speed : -speed, r.hue + random8(16));
  }
}

void fireworks(const Style &s) {
  fadeToBlackBy(leds, NUM_LEDS, 70);

  // Launch and fly the rockets
  for (uint8_t i = 0; i < s.rocketsAtOnce; i++) {
    Rocket &r = rockets[i];
    if (!r.active) {
      if (random8() < s.launchChance) {
        r = { 0, (int16_t)random16(200, 270), random8(), true };
      }
      continue;
    }
    r.pos += r.vel;
    r.vel -= 3;
    if (r.vel <= 20) {          // reached the top of its climb
      burst(r, s);
      r.active = false;
      continue;
    }
    uint8_t led = r.pos >> 8;
    if (led < NUM_LEDS) leds[led] += ROCKET_COLOUR;
  }

  // Move and draw the sparks
  for (uint8_t i = 0; i < MAX_SPARKS; i++) {
    Spark &p = sparks[i];
    if (p.life == 0) continue;
    p.pos += p.vel;
    p.vel -= p.vel / 16;        // air slows them down
    p.vel -= s.gravity;
    p.life = qsub8(p.life, s.sparkDecay + random8(3));
    if (p.pos < 0 || (p.pos >> 8) >= NUM_LEDS) { p.life = 0; continue; }

    CRGB c;
    if (s.crackle) {
      if (random8() < 110) continue;   // flicker on and off
      c = CRGB::White;
    } else {
      c = s.gold ? GOLD : CRGB(CHSV(p.hue, 255, 255));
      if (p.life > 210) c = blend(c, CRGB::White, (p.life - 210) * 5);   // white flash as it bursts
      c = blend(c, EMBER, 255 - p.life);                                 // burns down to orange
    }
    c.nscale8(p.life);
    leds[p.pos >> 8] += c;
  }
}

// One rocket at a time, each bursting into a different colour
void skyRockets()   { fireworks({ 6, 1, 10, 5, 0, false, false }); }

// Gold sparks that hang in the air and slowly droop back down the tree
void goldenWillow() { fireworks({ 5, 2, 12, 2, 2, false, true }); }

// Bursts of flickering white glitter
void crackle()      { fireworks({ 8, 2, 12, 4, 0, true, false }); }

// The big finish: three rockets in the air at once, bursting all over the tree
void grandFinale()  { fireworks({ 25, 3, 7, 6, 0, false, false }); }

typedef void (*Pattern)();
Pattern patterns[] = { skyRockets, goldenWillow, crackle, grandFinale };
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
