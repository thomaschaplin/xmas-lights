// A stand-in for the Arduino EEPROM library. The simulator keeps its contents
// while the page is open, through restarts and presses of the reset button.
#pragma once
#include "Arduino.h"

namespace sim { void eepromChanged(); }

struct EEPROMClass {
  uint8_t data[1024];
  EEPROMClass() { memset(data, 0xFF, sizeof data); }  // how a new board's EEPROM reads
  struct Ref {
    EEPROMClass &e;
    int i;
    operator uint8_t() const { return e.read(i); }
    Ref &operator=(uint8_t v) { e.write(i, v); return *this; }
    void update(uint8_t v) { e.update(i, v); }
  };
  uint8_t read(int i) const { return i >= 0 && i < (int)sizeof data ? data[i] : 0; }
  void write(int i, uint8_t v) { if (i >= 0 && i < (int)sizeof data) { data[i] = v; sim::eepromChanged(); } }
  void update(int i, uint8_t v) { if (read(i) != v) write(i, v); }
  uint16_t length() const { return sizeof data; }
  Ref operator[](int i) { return Ref{*this, i}; }
  template <class T> T &get(int i, T &t) const {
    for (size_t k = 0; k < sizeof(T); k++) ((uint8_t *)&t)[k] = read(i + (int)k);
    return t;
  }
  template <class T> const T &put(int i, const T &t) {
    for (size_t k = 0; k < sizeof(T); k++) update(i + (int)k, ((const uint8_t *)&t)[k]);
    return t;
  }
};
inline EEPROMClass EEPROM;
