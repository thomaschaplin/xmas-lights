// The three simple sketches (cylon, pink and blink). Those wait with delay(),
// which would make this sketch miss its timing, so here they work out what
// to show from millis() instead. They look the same.

namespace cylon {
// A single light sweeping along the strip in green and back in blue
void sweep() {
  uint8_t step = (millis() / 30) % (NUM_LEDS * 2);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  if (step < NUM_LEDS) leds[step] = CRGB::Green;
  else leds[NUM_LEDS * 2 - 1 - step] = CRGB::Blue;
}
const Pattern list[] PROGMEM = { sweep };
}  // namespace cylon

namespace pink {
// Every light solid pink, to check the wiring works
void solid() {
  fill_solid(leds, NUM_LEDS, CRGB::DeepPink);
}
const Pattern list[] PROGMEM = { solid };
}  // namespace pink

namespace blink {
// The first light blinking on and off once a second
void firstLight() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  if ((millis() / 1000) % 2 == 0) leds[0] = CRGB::White;
}
const Pattern list[] PROGMEM = { firstLight };
}  // namespace blink
