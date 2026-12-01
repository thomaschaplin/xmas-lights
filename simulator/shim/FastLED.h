// A stand-in for the parts of FastLED that light shows use. The integer maths
// mirrors FastLED's 8-bit routines so colours and fades round the same way.
// Adapted from FastLED, copyright (c) 2013 FastLED, MIT licensed: see LICENSE-FastLED.
#pragma once
#include "Arduino.h"
#include <vector>

typedef uint8_t fract8;
typedef uint16_t accum88;

// ---- maths ----
inline uint8_t scale8(uint8_t i, uint8_t s) { return (i * (1 + (uint16_t)s)) >> 8; }
inline uint8_t scale8_video(uint8_t i, uint8_t s) { return ((i * s) >> 8) + (i && s ? 1 : 0); }
inline uint16_t scale16(uint16_t i, uint16_t s) { return ((uint32_t)i * (1 + (uint32_t)s)) >> 16; }
inline uint8_t dim8_raw(uint8_t x) { return scale8(x, x); }
inline uint8_t dim8_video(uint8_t x) { return scale8_video(x, x); }
inline uint8_t qadd8(uint8_t a, uint8_t b) { unsigned t = a + b; return t > 255 ? 255 : t; }
inline uint8_t qsub8(uint8_t a, uint8_t b) { return a > b ? a - b : 0; }
inline uint8_t addmod8(uint8_t a, uint8_t b, uint8_t m) { return m ? (uint8_t)(a + b) % m : 0; }
inline uint8_t lerp8by8(uint8_t a, uint8_t b, fract8 f) { return b > a ? a + scale8(b - a, f) : a - scale8(a - b, f); }
inline uint8_t blend8(uint8_t a, uint8_t b, uint8_t amt) {
  uint16_t p = (a << 8) | b;
  p += b * amt;
  p -= a * amt;
  return p >> 8;
}
inline uint8_t map8(uint8_t in, uint8_t lo, uint8_t hi) { return lo + scale8(in, hi - lo); }
inline uint8_t triwave8(uint8_t in) { if (in & 0x80) in = 255 - in; return in << 1; }
inline uint8_t ease8InOutQuad(uint8_t i) {
  uint8_t j = (i & 0x80) ? 255 - i : i;
  uint8_t r = scale8(j, j) << 1;
  return (i & 0x80) ? 255 - r : r;
}
inline uint8_t ease8InOutCubic(uint8_t i) {
  uint8_t ii = scale8(i, i), iii = scale8(ii, i);
  uint16_t r = 3 * ii - 2 * iii;
  return r & 0x100 ? 255 : r;
}
inline uint8_t quadwave8(uint8_t in) { return ease8InOutQuad(triwave8(in)); }
inline uint8_t cubicwave8(uint8_t in) { return ease8InOutCubic(triwave8(in)); }

inline uint8_t sin8(uint8_t theta) {
  static const uint8_t tbl[] = {0, 49, 49, 41, 90, 27, 117, 10};
  uint8_t offset = theta;
  if (theta & 0x40) offset = 255 - offset;
  offset &= 0x3F;
  uint8_t sec = offset & 0x0F;
  if (theta & 0x40) ++sec;
  uint8_t s2 = (offset >> 4) * 2;
  int8_t y = ((tbl[s2 + 1] * sec) >> 4) + tbl[s2];
  if (theta & 0x80) y = -y;
  return (uint8_t)(y + 128);
}
inline uint8_t cos8(uint8_t theta) { return sin8(theta + 64); }
inline int16_t sin16(uint16_t theta) {
  static const uint16_t base[] = {0, 6393, 12539, 18204, 23170, 27245, 30273, 32137};
  static const uint8_t slope[] = {49, 48, 44, 38, 31, 23, 14, 4};
  uint16_t offset = (theta & 0x3FFF) >> 3;
  if (theta & 0x4000) offset = 2047 - offset;
  uint8_t section = offset / 256;
  int16_t y = slope[section] * ((uint8_t)offset / 2) + base[section];
  return theta & 0x8000 ? -y : y;
}
inline int16_t cos16(uint16_t theta) { return sin16(theta + 16384); }

// ---- random numbers ----
inline uint16_t rand16seed = 1337;
inline uint16_t random16() { return rand16seed = (uint16_t)(rand16seed * 2053u + 13849u); }
inline uint16_t random16(uint16_t lim) { return ((uint32_t)random16() * lim) >> 16; }
inline uint16_t random16(uint16_t lo, uint16_t hi) { return lo + random16(hi - lo); }
inline uint8_t random8() { uint16_t r = random16(); return (uint8_t)((r & 0xFF) + (r >> 8)); }
inline uint8_t random8(uint8_t lim) { return (random8() * lim) >> 8; }
inline uint8_t random8(uint8_t lo, uint8_t hi) { return lo + random8(hi - lo); }
inline void random16_set_seed(uint16_t s) { rand16seed = s; }
inline void random16_add_entropy(uint16_t e) { rand16seed += e; }

// ---- beats ----
inline uint16_t beat88(accum88 bpm, uint32_t base = 0) { return ((millis() - base) * bpm * 280) >> 16; }
inline uint16_t beat16(accum88 bpm, uint32_t base = 0) { return beat88(bpm < 256 ? bpm << 8 : bpm, base); }
inline uint8_t beat8(accum88 bpm, uint32_t base = 0) { return beat16(bpm, base) >> 8; }
inline uint8_t beatsin8(accum88 bpm, uint8_t lo = 0, uint8_t hi = 255, uint32_t base = 0, uint8_t phase = 0) {
  return lo + scale8(sin8(beat8(bpm, base) + phase), hi - lo);
}
inline uint16_t beatsin16(accum88 bpm, uint16_t lo = 0, uint16_t hi = 65535, uint32_t base = 0, uint16_t phase = 0) {
  return lo + scale16((uint16_t)(sin16(beat16(bpm, base) + phase) + 32768), hi - lo);
}
inline uint16_t beatsin88(accum88 bpm, uint16_t lo = 0, uint16_t hi = 65535, uint32_t base = 0, uint16_t phase = 0) {
  return lo + scale16((uint16_t)(sin16(beat88(bpm, base) + phase) + 32768), hi - lo);
}

// ---- colours ----
struct CHSV {
  union { uint8_t h; uint8_t hue; };
  union { uint8_t s; uint8_t sat; uint8_t saturation; };
  union { uint8_t v; uint8_t val; uint8_t value; };
  CHSV() : h(0), s(0), v(0) {}
  CHSV(uint8_t h_, uint8_t s_, uint8_t v_) : h(h_), s(s_), v(v_) {}
};
enum HSVHue { HUE_RED = 0, HUE_ORANGE = 32, HUE_YELLOW = 64, HUE_GREEN = 96, HUE_AQUA = 128, HUE_BLUE = 160, HUE_PURPLE = 192, HUE_PINK = 224 };

struct CRGB;
void hsv2rgb_rainbow(const CHSV &hsv, CRGB &rgb);

struct CRGB {
  union { uint8_t r; uint8_t red; };
  union { uint8_t g; uint8_t green; };
  union { uint8_t b; uint8_t blue; };

  enum HTMLColorCode : uint32_t {
    AliceBlue=0xF0F8FF, Amethyst=0x9966CC, AntiqueWhite=0xFAEBD7, Aqua=0x00FFFF, Aquamarine=0x7FFFD4,
    Azure=0xF0FFFF, Beige=0xF5F5DC, Bisque=0xFFE4C4, Black=0x000000, BlanchedAlmond=0xFFEBCD,
    Blue=0x0000FF, BlueViolet=0x8A2BE2, Brown=0xA52A2A, BurlyWood=0xDEB887, CadetBlue=0x5F9EA0,
    Chartreuse=0x7FFF00, Chocolate=0xD2691E, Coral=0xFF7F50, CornflowerBlue=0x6495ED, Cornsilk=0xFFF8DC,
    Crimson=0xDC143C, Cyan=0x00FFFF, DarkBlue=0x00008B, DarkCyan=0x008B8B, DarkGoldenrod=0xB8860B,
    DarkGray=0xA9A9A9, DarkGrey=0xA9A9A9, DarkGreen=0x006400, DarkKhaki=0xBDB76B, DarkMagenta=0x8B008B,
    DarkOliveGreen=0x556B2F, DarkOrange=0xFF8C00, DarkOrchid=0x9932CC, DarkRed=0x8B0000, DarkSalmon=0xE9967A,
    DarkSeaGreen=0x8FBC8F, DarkSlateBlue=0x483D8B, DarkSlateGray=0x2F4F4F, DarkSlateGrey=0x2F4F4F,
    DarkTurquoise=0x00CED1, DarkViolet=0x9400D3, DeepPink=0xFF1493, DeepSkyBlue=0x00BFFF, DimGray=0x696969,
    DimGrey=0x696969, DodgerBlue=0x1E90FF, FireBrick=0xB22222, FloralWhite=0xFFFAF0, ForestGreen=0x228B22,
    Fuchsia=0xFF00FF, Gainsboro=0xDCDCDC, GhostWhite=0xF8F8FF, Gold=0xFFD700, Goldenrod=0xDAA520,
    Gray=0x808080, Grey=0x808080, Green=0x008000, GreenYellow=0xADFF2F, Honeydew=0xF0FFF0, HotPink=0xFF69B4,
    IndianRed=0xCD5C5C, Indigo=0x4B0082, Ivory=0xFFFFF0, Khaki=0xF0E68C, Lavender=0xE6E6FA,
    LavenderBlush=0xFFF0F5, LawnGreen=0x7CFC00, LemonChiffon=0xFFFACD, LightBlue=0xADD8E6, LightCoral=0xF08080,
    LightCyan=0xE0FFFF, LightGoldenrodYellow=0xFAFAD2, LightGreen=0x90EE90, LightGrey=0xD3D3D3,
    LightGray=0xD3D3D3, LightPink=0xFFB6C1, LightSalmon=0xFFA07A, LightSeaGreen=0x20B2AA, LightSkyBlue=0x87CEFA,
    LightSlateGray=0x778899, LightSlateGrey=0x778899, LightSteelBlue=0xB0C4DE, LightYellow=0xFFFFE0,
    Lime=0x00FF00, LimeGreen=0x32CD32, Linen=0xFAF0E6, Magenta=0xFF00FF, Maroon=0x800000,
    MediumAquamarine=0x66CDAA, MediumBlue=0x0000CD, MediumOrchid=0xBA55D3, MediumPurple=0x9370DB,
    MediumSeaGreen=0x3CB371, MediumSlateBlue=0x7B68EE, MediumSpringGreen=0x00FA9A, MediumTurquoise=0x48D1CC,
    MediumVioletRed=0xC71585, MidnightBlue=0x191970, MintCream=0xF5FFFA, MistyRose=0xFFE4E1, Moccasin=0xFFE4B5,
    NavajoWhite=0xFFDEAD, Navy=0x000080, OldLace=0xFDF5E6, Olive=0x808000, OliveDrab=0x6B8E23, Orange=0xFFA500,
    OrangeRed=0xFF4500, Orchid=0xDA70D6, PaleGoldenrod=0xEEE8AA, PaleGreen=0x98FB98, PaleTurquoise=0xAFEEEE,
    PaleVioletRed=0xDB7093, PapayaWhip=0xFFEFD5, PeachPuff=0xFFDAB9, Peru=0xCD853F, Pink=0xFFC0CB,
    Plaid=0xCC5533, Plum=0xDDA0DD, PowderBlue=0xB0E0E6, Purple=0x800080, Red=0xFF0000, RosyBrown=0xBC8F8F,
    RoyalBlue=0x4169E1, SaddleBrown=0x8B4513, Salmon=0xFA8072, SandyBrown=0xF4A460, SeaGreen=0x2E8B57,
    Seashell=0xFFF5EE, Sienna=0xA0522D, Silver=0xC0C0C0, SkyBlue=0x87CEEB, SlateBlue=0x6A5ACD,
    SlateGray=0x708090, SlateGrey=0x708090, Snow=0xFFFAFA, SpringGreen=0x00FF7F, SteelBlue=0x4682B4,
    Tan=0xD2B48C, Teal=0x008080, Thistle=0xD8BFD8, Tomato=0xFF6347, Turquoise=0x40E0D0, Violet=0xEE82EE,
    Wheat=0xF5DEB3, White=0xFFFFFF, WhiteSmoke=0xF5F5F5, Yellow=0xFFFF00, YellowGreen=0x9ACD32,
    FairyLight=0xFFE42D, FairyLightNCC=0xFF9D2A
  };

  CRGB() : r(0), g(0), b(0) {}
  CRGB(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}
  CRGB(uint32_t c) : r(c >> 16), g(c >> 8), b(c) {}
  CRGB(HTMLColorCode c) : CRGB((uint32_t)c) {}
  CRGB(const CHSV &hsv) { hsv2rgb_rainbow(hsv, *this); }

  uint8_t &operator[](int i) { return i == 0 ? r : i == 1 ? g : b; }
  uint8_t operator[](int i) const { return i == 0 ? r : i == 1 ? g : b; }
  CRGB &setRGB(uint8_t x, uint8_t y, uint8_t z) { r = x; g = y; b = z; return *this; }
  CRGB &setHSV(uint8_t h, uint8_t s, uint8_t v) { return *this = CHSV(h, s, v); }
  CRGB &setHue(uint8_t h) { return *this = CHSV(h, 255, 255); }
  CRGB &operator+=(const CRGB &o) { r = qadd8(r, o.r); g = qadd8(g, o.g); b = qadd8(b, o.b); return *this; }
  CRGB &operator-=(const CRGB &o) { r = qsub8(r, o.r); g = qsub8(g, o.g); b = qsub8(b, o.b); return *this; }
  CRGB &operator|=(const CRGB &o) { r = std::max(r, o.r); g = std::max(g, o.g); b = std::max(b, o.b); return *this; }
  CRGB &operator&=(const CRGB &o) { r = std::min(r, o.r); g = std::min(g, o.g); b = std::min(b, o.b); return *this; }
  CRGB &operator|=(uint8_t d) { return *this |= CRGB(d, d, d); }
  CRGB &operator&=(uint8_t d) { return *this &= CRGB(d, d, d); }
  CRGB &operator/=(uint8_t d) { r /= d; g /= d; b /= d; return *this; }
  CRGB &operator>>=(uint8_t d) { r >>= d; g >>= d; b >>= d; return *this; }
  CRGB &operator*=(uint8_t d) { r = std::min(r * d, 255); g = std::min(g * d, 255); b = std::min(b * d, 255); return *this; }
  CRGB &operator%=(uint8_t d) { return nscale8_video(d); }
  CRGB operator-() const { return CRGB((uint8_t)(255 - r), (uint8_t)(255 - g), (uint8_t)(255 - b)); }
  explicit operator bool() const { return r || g || b; }
  CRGB &nscale8(uint8_t s) { r = ::scale8(r, s); g = ::scale8(g, s); b = ::scale8(b, s); return *this; }
  CRGB &nscale8(const CRGB &s) { r = ::scale8(r, s.r); g = ::scale8(g, s.g); b = ::scale8(b, s.b); return *this; }
  CRGB &nscale8_video(uint8_t s) { r = scale8_video(r, s); g = scale8_video(g, s); b = scale8_video(b, s); return *this; }
  CRGB scale8(uint8_t s) const { CRGB c = *this; return c.nscale8(s); }
  CRGB scale8(const CRGB &s) const { CRGB c = *this; return c.nscale8(s); }
  CRGB &fadeToBlackBy(uint8_t f) { return nscale8(255 - f); }
  CRGB &fadeLightBy(uint8_t f) { return nscale8_video(255 - f); }
  CRGB lerp8(const CRGB &o, fract8 f) const { return CRGB(lerp8by8(r, o.r, f), lerp8by8(g, o.g, f), lerp8by8(b, o.b, f)); }
  uint8_t getLuma() const { return ::scale8(r, 54) + ::scale8(g, 183) + ::scale8(b, 18); }
  uint8_t getAverageLight() const { return ::scale8(r, 85) + ::scale8(g, 85) + ::scale8(b, 85); }
  void maximizeBrightness(uint8_t lim = 255) {
    uint8_t m = std::max(r, std::max(g, b));
    if (m) { uint16_t f = ((uint16_t)lim * 256) / m; r = (r * f) / 256; g = (g * f) / 256; b = (b * f) / 256; }
  }
};
inline bool operator==(const CRGB &a, const CRGB &b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
inline bool operator!=(const CRGB &a, const CRGB &b) { return !(a == b); }
inline CRGB operator+(CRGB a, const CRGB &b) { return a += b; }
inline CRGB operator-(CRGB a, const CRGB &b) { return a -= b; }
inline CRGB operator|(CRGB a, const CRGB &b) { return a |= b; }
inline CRGB operator&(CRGB a, const CRGB &b) { return a &= b; }
inline CRGB operator*(CRGB a, uint8_t d) { return a *= d; }
inline CRGB operator/(CRGB a, uint8_t d) { return a /= d; }
inline CRGB operator%(CRGB a, uint8_t d) { return a %= d; }

inline void hsv2rgb_rainbow(const CHSV &hsv, CRGB &rgb) {
  uint8_t sat = hsv.s, val = hsv.v;
  uint8_t offset8 = (hsv.h & 0x1F) << 3;
  uint8_t third = scale8(offset8, 85), two = scale8(offset8, 170);
  uint8_t r = 0, g = 0, b = 0;
  switch (hsv.h >> 5) {
    case 0: r = 255 - third; g = third; break;
    case 1: r = 171; g = 85 + third; break;
    case 2: r = 171 - two; g = 170 + third; break;
    case 3: g = 255 - third; b = third; break;
    case 4: g = 171 - two; b = 85 + two; break;
    case 5: r = third; b = 255 - third; break;
    case 6: r = 85 + third; b = 171 - third; break;
    case 7: r = 170 + third; b = 85 - third; break;
  }
  if (sat == 0) r = g = b = 255;
  else if (sat != 255) {
    uint8_t desat = scale8_video(255 - sat, 255 - sat), keep = 255 - desat;
    r = scale8(r, keep) + desat; g = scale8(g, keep) + desat; b = scale8(b, keep) + desat;
  }
  if (val != 255) {
    val = scale8_video(val, val);
    if (!val) r = g = b = 0;
    else { r = scale8(r, val); g = scale8(g, val); b = scale8(b, val); }
  }
  rgb.r = r; rgb.g = g; rgb.b = b;
}

// ---- whole-strip helpers ----
inline void fill_solid(CRGB *l, int n, const CRGB &c) { for (int i = 0; i < n; i++) l[i] = c; }
inline void fill_rainbow(CRGB *l, int n, uint8_t hue, uint8_t step = 5) {
  for (int i = 0; i < n; i++, hue += step) l[i] = CHSV(hue, 240, 255);
}
inline void nscale8(CRGB *l, uint16_t n, uint8_t s) { for (int i = 0; i < n; i++) l[i].nscale8(s); }
inline void nscale8_video(CRGB *l, uint16_t n, uint8_t s) { for (int i = 0; i < n; i++) l[i].nscale8_video(s); }
inline void fadeToBlackBy(CRGB *l, uint16_t n, uint8_t f) { nscale8(l, n, 255 - f); }
inline void fadeLightBy(CRGB *l, uint16_t n, uint8_t f) { nscale8_video(l, n, 255 - f); }
inline void fadeUsingColor(CRGB *l, uint16_t n, const CRGB &c) { for (int i = 0; i < n; i++) l[i].nscale8(c); }
inline CRGB &nblend(CRGB &a, const CRGB &b, fract8 amt) {
  if (amt == 0) return a;
  if (amt == 255) return a = b;
  a.r = blend8(a.r, b.r, amt); a.g = blend8(a.g, b.g, amt); a.b = blend8(a.b, b.b, amt);
  return a;
}
inline CRGB blend(const CRGB &a, const CRGB &b, fract8 amt) { CRGB c = a; return nblend(c, b, amt); }
inline void blur1d(CRGB *l, uint16_t n, fract8 amt) {
  uint8_t keep = 255 - amt, seep = amt >> 1;
  CRGB carry;
  for (int i = 0; i < n; i++) {
    CRGB cur = l[i], part = cur;
    part.nscale8(seep);
    cur.nscale8(keep);
    cur += carry;
    if (i) l[i - 1] += part;
    l[i] = cur;
    carry = part;
  }
}
inline void fill_gradient_RGB(CRGB *l, uint16_t a, CRGB ca, uint16_t b, CRGB cb) {
  if (b < a) { std::swap(a, b); std::swap(ca, cb); }
  int d = b - a;
  for (int i = 0; i <= d; i++) {
    auto mix = [&](uint8_t x, uint8_t y) { return (uint8_t)(d ? x + (y - x) * i / d : x); };
    l[a + i] = CRGB(mix(ca.r, cb.r), mix(ca.g, cb.g), mix(ca.b, cb.b));
  }
}
inline void fill_gradient_RGB(CRGB *l, uint16_t n, const CRGB &a, const CRGB &b) { if (n) fill_gradient_RGB(l, 0, a, n - 1, b); }

inline CRGB HeatColor(uint8_t t) {
  uint8_t t192 = scale8_video(t, 191), ramp = (t192 & 0x3F) << 2;
  if (t192 & 0x80) return CRGB(255, 255, ramp);
  if (t192 & 0x40) return CRGB(255, ramp, 0);
  return CRGB(ramp, 0, 0);
}

// ---- palettes ----
enum TBlendType { NOBLEND = 0, LINEARBLEND = 1, LINEARBLEND_NOWRAP = 2 };
struct CRGBPalette16 {
  CRGB entries[16];
  CRGBPalette16() {}
  CRGBPalette16(const CRGB &c) { fill_solid(entries, 16, c); }
  CRGBPalette16(const CHSV &c) : CRGBPalette16(CRGB(c)) {}
  CRGBPalette16(const CRGB &a, const CRGB &b) { fill_gradient_RGB(entries, 16, a, b); }
  CRGBPalette16(const CRGB &a, const CRGB &b, const CRGB &c) {
    fill_gradient_RGB(entries, 0, a, 8, b); fill_gradient_RGB(entries, 8, b, 15, c);
  }
  CRGBPalette16(const CRGB &a, const CRGB &b, const CRGB &c, const CRGB &d) {
    fill_gradient_RGB(entries, 0, a, 5, b); fill_gradient_RGB(entries, 5, b, 10, c); fill_gradient_RGB(entries, 10, c, 15, d);
  }
  CRGBPalette16(const CRGB &a, const CRGB &b, const CRGB &c, const CRGB &d, const CRGB &e, const CRGB &f, const CRGB &g, const CRGB &h,
                const CRGB &i, const CRGB &j, const CRGB &k, const CRGB &l, const CRGB &m, const CRGB &n, const CRGB &o, const CRGB &p)
      : entries{a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p} {}
  CRGBPalette16(const uint32_t (&t)[16]) { for (int i = 0; i < 16; i++) entries[i] = CRGB(t[i]); }
  CRGB &operator[](int i) { return entries[i & 15]; }
  const CRGB &operator[](int i) const { return entries[i & 15]; }
};
typedef const uint32_t TProgmemRGBPalette16[16];
inline const TProgmemRGBPalette16 RainbowColors_p = {
  0xFF0000, 0xD52A00, 0xAB5500, 0xAB7F00, 0xABAB00, 0x56D500, 0x00FF00, 0x00D52A,
  0x00AB55, 0x0056AA, 0x0000FF, 0x2A00D5, 0x5500AB, 0x7F0081, 0xAB0055, 0xD5002B};
inline const TProgmemRGBPalette16 PartyColors_p = {
  0x5500AB, 0x84007C, 0xB5004B, 0xE5001B, 0xE81700, 0xB84700, 0xAB7700, 0xABAB00,
  0xAB5500, 0xDD2200, 0xF2000E, 0xC2003E, 0x8F0071, 0x5F00A1, 0x2F00D0, 0x0007F9};
inline const TProgmemRGBPalette16 HeatColors_p = {
  0x000000, 0x330000, 0x660000, 0x990000, 0xCC0000, 0xFF0000, 0xFF3300, 0xFF6600,
  0xFF9900, 0xFFCC00, 0xFFFF00, 0xFFFF33, 0xFFFF66, 0xFFFF99, 0xFFFFCC, 0xFFFFFF};

inline CRGB ColorFromPalette(const CRGBPalette16 &pal, uint8_t index, uint8_t bright = 255, TBlendType type = LINEARBLEND) {
  if (type == LINEARBLEND_NOWRAP) index = (index * 240) >> 8;
  uint8_t lo = index & 0x0F;
  CRGB c = pal[index >> 4];
  if (lo && type != NOBLEND) {
    uint8_t f2 = lo << 4;
    CRGB a = c.scale8(255 - f2), b = pal[(index >> 4) + 1].scale8(f2);
    c = CRGB((uint8_t)(a.r + b.r), (uint8_t)(a.g + b.g), (uint8_t)(a.b + b.b));
  }
  if (bright == 0) return CRGB();
  return bright == 255 ? c : c.scale8((uint8_t)(bright + 1));
}
inline void fill_palette(CRGB *l, uint16_t n, uint8_t start, uint8_t step, const CRGBPalette16 &p, uint8_t bright = 255, TBlendType t = LINEARBLEND) {
  for (int i = 0; i < n; i++, start += step) l[i] = ColorFromPalette(p, start, bright, t);
}

// ---- timers ----
struct SimEvery {
  uint32_t unit, period, prev;
  SimEvery(uint32_t u, uint32_t p) : unit(u), period(p), prev(now()) {}
  uint32_t now() const { return millis() / unit; }
  void setPeriod(uint32_t p) { period = p; }
  void reset() { prev = now(); }
  bool ready() {
    uint32_t t = now();
    if (t - prev < period) return false;
    prev = t;
    return true;
  }
  operator bool() { return ready(); }
};
struct CEveryNMillis : SimEvery { CEveryNMillis(uint32_t p) : SimEvery(1, p) {} };
struct CEveryNSeconds : SimEvery { CEveryNSeconds(uint32_t p) : SimEvery(1000, p) {} };
struct CEveryNMinutes : SimEvery { CEveryNMinutes(uint32_t p) : SimEvery(60000, p) {} };
#define SIM_CAT_(a, b) a##b
#define SIM_CAT(a, b) SIM_CAT_(a, b)
#define EVERY_N_MILLIS_I(name, n) static CEveryNMillis name(n); if (name)
#define EVERY_N_MILLISECONDS_I(name, n) EVERY_N_MILLIS_I(name, n)
#define EVERY_N_SECONDS_I(name, n) static CEveryNSeconds name(n); if (name)
#define EVERY_N_MILLIS(n) EVERY_N_MILLIS_I(SIM_CAT(simTimer, __COUNTER__), n)
#define EVERY_N_MILLISECONDS(n) EVERY_N_MILLIS(n)
#define EVERY_N_SECONDS(n) EVERY_N_SECONDS_I(SIM_CAT(simTimer, __COUNTER__), n)
#define EVERY_N_MINUTES(n) static CEveryNMinutes SIM_CAT(simTimer, __LINE__)(n); if (SIM_CAT(simTimer, __LINE__))

// ---- the controller ----
enum EOrder { RGB = 0012, RBG = 0021, GRB = 0102, GBR = 0120, BRG = 0201, BGR = 0210 };
enum : uint32_t { TypicalLEDStrip = 0xFFB0F0, TypicalSMD5050 = 0xFFB0F0, TypicalPixelString = 0xFFE08C, UncorrectedColor = 0xFFFFFF };
template <uint8_t PIN, EOrder O> struct WS2812B {};
template <uint8_t PIN, EOrder O> struct WS2812 {};
template <uint8_t PIN, EOrder O> struct WS2811 {};
template <uint8_t PIN, EOrder O> struct SK6812 {};
template <uint8_t PIN> struct NEOPIXEL {};

struct CLEDController {
  CRGB *data;
  int count;
  EOrder order;
  CRGB correction = CRGB(255, 255, 255);
  CLEDController &setCorrection(const CRGB &c) { correction = c; return *this; }
  CLEDController &setCorrection(uint32_t c) { return setCorrection(CRGB(c)); }
  CLEDController &setTemperature(const CRGB &) { return *this; }
  CLEDController &setDither(uint8_t = 1) { return *this; }
  CRGB *leds() { return data; }
  int size() { return count; }
};

struct CFastLED {
  std::vector<CLEDController *> strips;
  uint8_t bright = 255;
  uint32_t minMicros = 0;
  uint64_t lastShow = 0;

  template <template <uint8_t, EOrder> class C, uint8_t PIN, EOrder O = RGB>
  CLEDController &addLeds(CRGB *d, int nOrOffset, int n = 0) { return add(d, nOrOffset, n, O); }
  template <template <uint8_t> class C, uint8_t PIN>
  CLEDController &addLeds(CRGB *d, int nOrOffset, int n = 0) { return add(d, nOrOffset, n, GRB); }
  CLEDController &add(CRGB *d, int a, int n, EOrder o) {
    strips.push_back(new CLEDController{n > 0 ? d + a : d, n > 0 ? n : a, o});
    minMicros = std::max<uint32_t>(minMicros, 2500);  // WS281x strips are capped at 400 fps
    return *strips.back();
  }
  CLEDController &operator[](int i) { return *strips.at(i); }
  int count() { return (int)strips.size(); }
  int size() { return strips.empty() ? 0 : strips[0]->count; }
  CRGB *leds() { return strips.empty() ? nullptr : strips[0]->data; }
  void setBrightness(uint8_t b) { bright = b; }
  uint8_t getBrightness() { return bright; }
  void setMaxRefreshRate(uint16_t hz, bool constrainOnly = false) {
    uint32_t m = hz ? 1000000 / hz : 0;
    minMicros = constrainOnly ? std::max(minMicros, m) : m;
  }
  void setCorrection(uint32_t c) { for (auto *s : strips) s->setCorrection(CRGB(c)); }
  void setTemperature(uint32_t) {}
  void setDither(uint8_t = 1) {}
  void setMaxPowerInVoltsAndMilliamps(uint8_t, uint32_t) {}
  void setMaxPowerInMilliWatts(uint32_t) {}
  void countFPS(int = 25) {}
  void clear(bool write = false) { clearData(); if (write) show(); }
  void clearData() { for (auto *s : strips) fill_solid(s->data, s->count, CRGB()); }
  void showColor(const CRGB &c) { for (auto *s : strips) { std::vector<CRGB> keep(s->data, s->data + s->count); fill_solid(s->data, s->count, c); show(); std::copy(keep.begin(), keep.end(), s->data); } }
  void show(uint8_t b) { uint8_t old = bright; bright = b; show(); bright = old; }
  void show();
  void delay(unsigned long ms) {
    uint32_t start = millis();
    do { show(); } while (millis() - start < ms);
  }
};
inline CFastLED FastLED;
#define FastLED_DELAY(ms) FastLED.delay(ms)
