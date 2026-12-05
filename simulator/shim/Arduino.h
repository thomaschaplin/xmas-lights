// A small stand-in for the Arduino core, so sketches run on your computer.
// Time is virtual: it only moves through delay(), show(), millis() and loop().
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <algorithm>
#include <type_traits>

namespace sim {
uint64_t nowMicros();
void advance(uint64_t us);
void serialWrite(const std::string &text);
void keepAcrossReset(void *data, size_t size);
// Variables marked __attribute__((section(".noinit"))) keep their value when
// the reset button is pressed, as on the board. The simulator rewrites the mark
// into one of these.
struct NoInit { NoInit(void *data, size_t size) { keepAcrossReset(data, size); } };
}

typedef uint8_t byte;
typedef bool boolean;
typedef uint16_t word;

inline uint32_t millis() { sim::advance(2); return (uint32_t)(sim::nowMicros() / 1000); }
inline uint32_t micros() { sim::advance(4); return (uint32_t)sim::nowMicros(); }
inline void delay(uint32_t ms) { sim::advance((uint64_t)ms * 1000); }
inline void delayMicroseconds(uint32_t us) { sim::advance(us); }
inline void yield() {}

enum { LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1, INPUT_PULLUP = 2, LED_BUILTIN = 13 };
enum { A0 = 14, A1, A2, A3, A4, A5 };
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return HIGH; }
inline void analogWrite(int, int) {}
inline int analogRead(int) { return ::rand() % 1024; }  // a floating pin reads noise

inline long random(long n) { return n > 0 ? ::rand() % n : 0; }
inline long random(long lo, long hi) { return lo >= hi ? lo : lo + random(hi - lo); }
inline void randomSeed(unsigned long s) { ::srand((unsigned)s); }
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
template <class A, class B> auto min(A a, B b) -> std::common_type_t<A, B> { return a < b ? a : b; }
template <class A, class B> auto max(A a, B b) -> std::common_type_t<A, B> { return a > b ? a : b; }
template <class T, class L, class H> T constrain(T x, L lo, H hi) { return x < lo ? (T)lo : x > hi ? (T)hi : x; }
template <class T> auto sq(T x) { return x * x; }
using std::abs;

#define PROGMEM
#define F(text) (text)
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
#define pgm_read_ptr(p) (*(void *const *)(p))
#define memcpy_P memcpy
#define PI 3.1415926535897932
#define TWO_PI 6.283185307179586
#define bitRead(v, b) (((v) >> (b)) & 1)

struct SerialPort {
  void begin(unsigned long) {}
  operator bool() const { return true; }
  int available() { return 0; }
  int read() { return -1; }
  void print(const char *s) { sim::serialWrite(s); }
  void print(const std::string &s) { sim::serialWrite(s); }
  void print(char c) { sim::serialWrite(std::string(1, c)); }
  template <class T, class = std::enable_if_t<std::is_arithmetic<T>::value>> void print(T v) {
    if constexpr (std::is_floating_point<T>::value) {
      char b[48]; snprintf(b, sizeof b, "%.2f", (double)v); sim::serialWrite(b);
    } else sim::serialWrite(std::to_string(v));
  }
  template <class T> void println(const T &v) { print(v); println(); }
  void println() { sim::serialWrite("\n"); }
};
inline SerialPort Serial;
