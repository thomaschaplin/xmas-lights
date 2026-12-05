// Every show in one sketch. Press the board's reset button to move on to the
// next show. The board remembers which show it was on, so after a power cut it
// carries on with the same one.
#include <EEPROM.h>
#include "FastLED.h"

#define NUM_LEDS 50
#define DATA_PIN 6
#define CHIPSET WS2812B

CRGB leds[NUM_LEDS];
typedef void (*Pattern)();

#include "christmas.h"
#include "blues.h"
#include "purple-parade.h"
#include "rainbow.h"
#include "funky.h"
#include "rave.h"
#include "purple-white-disco.h"
#include "festive-green.h"
#include "rgb-test.h"
#include "fireworks.h"
#include "fireside.h"
#include "northern-lights.h"
#include "warm-white.h"
#include "sweet-shop.h"
#include "bedtime.h"
#include "simple.h"

struct Show {
  const Pattern *patterns;
  uint8_t count;        // how many patterns
  uint8_t brightness;   // 0–255
  uint8_t seconds;      // how long each pattern plays
  uint8_t fps;          // frames per second
  void (*tick)();       // extra work each frame, or nullptr
};

#define PATTERNS(ns) ns::list, sizeof(ns::list) / sizeof(ns::list[0])

// The order the reset button steps through them. Reorder, or remove any you don't want.
// This list and every show's pattern list live in flash (PROGMEM) rather than RAM,
// because the Uno only has 2 KB of RAM and would otherwise run short.
const Show shows[] PROGMEM = {
  { PATTERNS(christmas),    40, 10,  60, nullptr },
  { PATTERNS(blues),        40, 10,  60, nullptr },
  { PATTERNS(purpleParade), 40, 10,  60, nullptr },
  { PATTERNS(rainbow),      40, 10,  60, rainbow::tick },
  { PATTERNS(funky),        40,  8,  60, funky::tick },
  { PATTERNS(rave),         60,  8, 120, rave::tick },
  { PATTERNS(purpleWhiteDisco), 40, 10, 60, nullptr },
  { PATTERNS(festiveGreen), 64, 10,  60, festiveGreen::tick },
  { PATTERNS(rgbTest),      40, 10,  60, rgbTest::tick },
  { PATTERNS(fireworks),    40, 12,  60, nullptr },
  { PATTERNS(fireside),     40, 15,  60, nullptr },
  { PATTERNS(northernLights), 40, 15, 60, nullptr },
  { PATTERNS(warmWhite),    40, 15,  60, nullptr },
  { PATTERNS(sweetShop),    40, 10,  60, nullptr },
  { PATTERNS(bedtime),      40, 20,  30, bedtime::tick },
  { PATTERNS(cylon),        10, 10,  60, nullptr },
  { PATTERNS(pink),         10, 10,  60, nullptr },
  { PATTERNS(blink),        10, 10,  60, nullptr },
};
const uint8_t NUM_SHOWS = sizeof(shows) / sizeof(shows[0]);

// Where in EEPROM the current show is kept. EEPROM survives power cuts.
#define SHOW_ADDRESS 0

// The Arduino clears memory when it powers up but not when the reset button
// is pressed. So if this still holds BOOT_MARK, the button was pressed.
uint32_t bootMark __attribute__((section(".noinit")));
const uint32_t BOOT_MARK = 0x58AA5E75;

uint8_t show = 0;
Show current;   // RAM copy of the show that is playing
uint8_t pattern = 0;
uint32_t patternStarted = 0;

// Lights one LED per show number for a moment, so you can see which show is next
void announceShow() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  fill_solid(leds, show + 1, CRGB(255, 160, 0));
  FastLED.setBrightness(40);
  FastLED.show();
  delay(1000);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
}

void setup() {
  bool buttonPressed = bootMark == BOOT_MARK;
  bootMark = BOOT_MARK;

  show = EEPROM.read(SHOW_ADDRESS);
  if (show >= NUM_SHOWS) show = 0;  // a brand-new board's EEPROM reads 255
  if (buttonPressed) {
    show = (show + 1) % NUM_SHOWS;
    EEPROM.update(SHOW_ADDRESS, show);
  } else {
    delay(3000);  // give the LEDs' power a moment to settle
  }

  FastLED.addLeds<CHIPSET, DATA_PIN>(leds, NUM_LEDS);
  random16_add_entropy(analogRead(A0));
  announceShow();
  memcpy_P(&current, &shows[show], sizeof(Show));
  FastLED.setBrightness(current.brightness);
  patternStarted = millis();
}

void loop() {
  const Show &s = current;
  Pattern draw = (Pattern)pgm_read_ptr(&s.patterns[pattern]);
  draw();
  FastLED.show();
  FastLED.delay(1000 / s.fps);
  if (s.tick) s.tick();

  if (millis() - patternStarted >= s.seconds * 1000UL) {
    pattern = (pattern + 1) % s.count;
    patternStarted = millis();
  }
}
