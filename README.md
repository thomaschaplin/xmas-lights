<p align="center">
  <img src="docs/logo.svg" alt="xmas-lights logo: a Christmas tree made from a string of lights" width="180">
</p>

<h1 align="center">xmas-lights</h1>

Programmable Christmas lights powered by an Arduino Uno and a strip of 50 WS2812B LEDs.
Each folder in this repo is one complete light show. Pick a vibe, upload it, and the lights take it from there.

## ✨ The shows

| Sketch | Vibe | What it does |
| --- | --- | --- |
| [`all-shows`](all-shows/all-shows.ino) | 🎁 All of them | Every show below in one upload. Press the board's reset button to move on to the next one ([how it works](#-all-shows-on-one-board)) |
| [`christmas`](christmas/christmas.ino) | 🎅 Festive | Candy-cane stripes, classic twinkling bulbs, a starry night, snowfall, red and green sparkle, and the strip "decorating the tree" one light at a time |
| [`blues`](blues/blues.ino) | 🌊 Ocean | Eight shades from navy to ice blue: rolling ocean waves, deep-sea bubbles, comets, ripples, zig-zags, block shuffles and icy twinkles |
| [`purple-parade`](purple-parade/purple-parade.ino) | 💜 Regal | Violet, lavender and magenta marching bands, parade floats, confetti from the crowd, and a slow purple breathe |
| [`rainbow`](rainbow/rainbow.ino) | 🌈 Colourful | Flowing rainbows, glitter, full-strip colour cycles, ripples, wipes, and a rainbow burst from the middle |
| [`rave`](rave/rave.ino) | 🔊 128 BPM | Beat-synced neon flashes, laser chases, acid rainbows, block parties and a magenta/cyan split |
| [`funky`](funky/funky.ino) | 🕺 Disco | Rainbow wave, confetti, juggling dots, a pink/cyan disco swap, and a pink heartbeat |
| [`purple-white-disco`](purple-white-disco/purple-white-disco.ino) | 🪩 120 BPM | A purple mirror ball with white glints, beat-swapping blocks, white dancers, a purple-to-white wave, a white flash on every bar, and sparks bursting from the middle |
| [`festive-green`](festive-green/festive-green.ino) | 🎄 Evergreen | Gliding garlands, golden baubles, holly with red berries, marching bands of green, snow on the pines and an emerald glow, while the whole strip slowly breathes from dim to bright |
| [`rgb-test`](rgb-test/rgb-test.ino) | 🎨 Every colour | Red, green, blue and white wipes to check the wiring, then the whole colour wheel as a solid fade, breathing rainbow, colour steps, comets, a kaleidoscope, plasma and confetti |
| [`fireworks`](fireworks/fireworks.ino) | 🎆 Bonfire night | Rockets climb the tree and burst into colour, golden willows droop back down, white glitter crackles, and a grand finale fills the sky |
| [`fireside`](fireside/fireside.ino) | 🔥 Cosy | A flickering log fire rising up the tree, a roaring blaze, glowing embers with the odd crackle, and warm firelight dancing on the walls |
| [`northern-lights`](northern-lights/northern-lights.ino) | 🌌 Arctic | Slow curtains of green, teal and violet drifting across a starry sky, sweeping bands, faint glimmers and an aurora rippling up from the bottom |
| [`warm-white`](warm-white/warm-white.ino) | 🕯️ Classic | Old-fashioned warm white bulbs: a gentle twinkle, catching-the-light sparkles, a string of old fairy lights with a loose bulb, and a slow glow |
| [`sweet-shop`](sweet-shop/sweet-shop.ino) | 🍬 Pastel | Bubblegum, mint, lemon and lilac: candy stripes, popping bonbons, a pick 'n' mix shuffle and a melting pastel swirl |
| [`bedtime`](bedtime/bedtime.ino) | 😴 Sleepy | Soft moonlight, a warm lullaby glow and sleepy stars, dimming slowly over 30 minutes to a faint night light |
| [`pink`](pink/pink.ino) | 💗 Smoke test | Every light solid pink. Use it to check the wiring works |
| [`cylon`](cylon/cylon.ino) | 🤖 Retro | A single light sweeping back and forth |
| [`blink`](blink/blink.ino) | 💡 Hello world | The first light blinking on and off |

Each multi-pattern show switches to its next pattern every 8 to 20 seconds and loops forever.

## 🔌 Hardware

- Arduino Uno R3 (or a clone such as an Elegoo Uno)
- A strip or string of **50 × WS2812B** addressable LEDs
- LED data wire connected to **pin 6**
- 5V and GND from a suitable power supply

At the default brightness the strip is happy running off USB. If you turn the brightness way up, power the LEDs from a dedicated 5V supply and connect its ground to the Arduino's GND.

## 🖥️ Try it without the Arduino

![The simulator in a browser: a Christmas tree in a dark room, playing the Christmas, Rainbow, Purple parade and Blues shows in turn](docs/simulator.gif)

The simulator runs the real sketches on your computer and shows them on a virtual tree whose branches, room and presents are lit by the simulated LEDs (it needs a browser with WebGL 2). No board, arduino-cli or FastLED install needed, just [Node.js](https://nodejs.org) 20+ and a C++ compiler (on a Mac: `xcode-select --install`).

```bash
node simulator/server.mjs
```

Open <http://localhost:4180> and pick a show. If that port is taken, put `PORT=4181` (or any free port) before the command. Every time you save a sketch it rebuilds and restarts in about half a second, and compile errors appear on the page. New show folders appear in the list by themselves.

- **Pattern** holds one pattern on repeat while you work on it. It works for any sketch with a `patterns[]` list and a `current` index.
- **Pause**, **Step** and **Speed** help you check fast effects. Space pauses and the right arrow steps.
- **Strip order** previews what happens if your LEDs expect a different colour order from the sketch.
- **Real brightness** dims the preview to match `BRIGHTNESS`. The power estimate turns red above USB's 500 mA.
- Hover over a light to see its index and colour.

The simulator uses its own copy of FastLED's maths in [`simulator/shim`](simulator/shim), covering the commonly used functions. Some things only the real board can tell you: whether a sketch fits in the Uno's memory, how fast it runs there, and bugs from the Uno's 16-bit `int` (it is 32-bit here). FastLED's dithering, colour temperature and power limiting are not simulated. Do a final `arduino-cli compile` before you upload.

## 🚀 Quick start

Install [arduino-cli](https://arduino.github.io/arduino-cli/), the AVR board core and the [FastLED](https://fastled.io) library:

```bash
brew install arduino-cli
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli lib install FastLED
```

Find the board's serial port:

```bash
arduino-cli board list
```

Compile and upload a show (replace the port with yours):

```bash
arduino-cli compile --fqbn arduino:avr:uno christmas
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn arduino:avr:uno christmas
```

The lights start about 3 seconds after the board restarts. The show stays on the board after you unplug it, so any USB phone charger can power it next to the tree.

### 🩹 Upload says "not in sync"?

Many Uno clones ship with the older bootloader, which only talks at 57600 baud. Upload as an old-bootloader Nano instead. It's the same chip, so this works fine:

```bash
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn arduino:avr:nano:cpu=atmega328old christmas
```

### 🍎 Compile says "bad CPU type in executable"?

The compiler that comes with the Arduino AVR core is built for Intel Macs. On an Apple Silicon Mac, install Rosetta once and compile again:

```bash
softwareupdate --install-rosetta --agree-to-license
```

## 🔁 All shows on one board

Upload `all-shows` once and every show is on the board:

```bash
arduino-cli compile --fqbn arduino:avr:uno all-shows
arduino-cli upload -p /dev/cu.usbserial-XXXX --fqbn arduino:avr:uno all-shows
```

- **Press the reset button** on the Arduino to move on to the next show. After the last one it goes back to the first.
- When a show starts, the first few lights glow gold for a second to show which number it is. Count the gold lights and look it up below.
- **The board remembers its show** after you unplug it, so it comes back on with the show you last picked.

| Gold lights | Show |
| :---: | --- |
| 1 | 🎅 `christmas` |
| 2 | 🌊 `blues` |
| 3 | 💜 `purple-parade` |
| 4 | 🌈 `rainbow` |
| 5 | 🕺 `funky` |
| 6 | 🔊 `rave` |
| 7 | 🪩 `purple-white-disco` |
| 8 | 🎄 `festive-green` |
| 9 | 🎨 `rgb-test` |
| 10 | 🎆 `fireworks` |
| 11 | 🔥 `fireside` |
| 12 | 🌌 `northern-lights` |
| 13 | 🕯️ `warm-white` |
| 14 | 🍬 `sweet-shop` |
| 15 | 😴 `bedtime` |
| 16 | 🤖 `cylon` |
| 17 | 💗 `pink` |
| 18 | 💡 `blink` |

After 18 it goes back to 1. To change the order or leave some out, edit the `shows[]` list in [`all-shows.ino`](all-shows/all-shows.ino). Each show's patterns are copied into a file in [`all-shows`](all-shows), so if you change a show, change its copy there as well.

How the board tells the button from a power cut: the Uno wipes its memory when it powers up but not when you press reset, so the sketch leaves a marker in memory and checks for it at start-up. Uploading resets the board in the same way, so after an upload it may start on the show after the one it was on.

In the simulator, **Reset button** presses the reset button and **Restart** is like unplugging and plugging back in.

## 🎛️ Make it yours

Every sketch has the same settings at the top:

```cpp
#define NUM_LEDS 50       // how many LEDs are on your strip
#define DATA_PIN 6        // which pin the data wire is on
#define BRIGHTNESS 40     // 0–255
#define MODE_SECONDS 10   // how long each pattern plays
```

`rave` also has a `BPM` setting so you can match it to your music.

Each pattern is a plain function. To add your own, write a new one, then add it to the `patterns[]` list near the bottom of the sketch.

**Colours look wrong?** Upload `rgb-test`: its first pattern wipes red, then green, then blue. If reds appear green, your strip uses a different colour order. Change the `addLeds` line to `FastLED.addLeds<CHIPSET, DATA_PIN, GRB>(...)`.

## ⚠️ A note on flashing lights

The `rave` and `purple-white-disco` shows flash in time with the beat, and both are in `all-shows`. If anyone watching is sensitive to flashing lights, pick one of the calmer shows such as `christmas`, `blues` or `rainbow`.

## 📄 Licence

[MIT](LICENSE). The simulator's [`FastLED.h`](simulator/shim/FastLED.h) is adapted from [FastLED](https://github.com/FastLED/FastLED), which is also MIT licensed ([notice](simulator/shim/LICENSE-FastLED)).

---

Made with FastLED and plenty of festive spirit. 🎁

The hardware was given to me as an office Secret Santa present at work. I later found out my Secret Santa was [jakepearse](https://github.com/jakepearse), so thank you to him! 🎅
