// Runs a sketch against the wall clock, reporting frames on stdout and taking
// commands on stdin. Included after the sketch by the generated main file.
//   out: F <ms> <brightness> <hex wire bytes> | P <pattern> | S <serial text as hex>
//        E <EEPROM as hex> when it changes | R <.noinit memory as hex> when reset is pressed
// With SIM_PREVIEW set it runs flat out for a moment, prints its fullest frame and exits.
//   in:  pause 0|1 | step <us> | speed <x> | pattern <n, -1 = automatic> | reset 0
// The server restarts it after R, passing back SIM_NOINIT, and always passes SIM_EEPROM.
#pragma once
#include <atomic>
#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>
#include <unistd.h>
#include <vector>
#include "EEPROM.h"

namespace sim {
using Clock = std::chrono::steady_clock;
static uint64_t now_ = 0;             // virtual microseconds
static bool ready_ = false;           // false during setup(), which isn't slowed to real time
static std::atomic<bool> paused_{false};
static std::atomic<int64_t> step_{0};
static std::atomic<double> speed_{1};
static std::atomic<int> pattern_{-1};
static std::atomic<bool> reset_{false};
static std::string pending_, sent_;
static Clock::time_point lastEmit_, anchorReal_;
static uint64_t anchorVirt_ = 0;
static double anchorSpeed_ = 1;

static bool preview_ = false;
static uint64_t previewEnd_ = ~0ull;

uint64_t nowMicros() { return now_; }

static void out(const std::string &line) {
  std::string l = line + "\n";
  for (size_t i = 0; i < l.size();) {
    ssize_t n = ::write(1, l.data() + i, l.size() - i);
    if (n <= 0) _exit(0);
    i += n;
  }
}
static std::string hex(const uint8_t *d, size_t n) {
  static const char *digits = "0123456789abcdef";
  std::string s;
  s.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { s += digits[d[i] >> 4]; s += digits[d[i] & 15]; }
  return s;
}
void serialWrite(const std::string &t) { out("S " + hex((const uint8_t *)t.data(), t.size())); }

static std::vector<std::pair<uint8_t *, size_t>> &kept() { static std::vector<std::pair<uint8_t *, size_t>> k; return k; }
void keepAcrossReset(void *data, size_t size) { kept().push_back({(uint8_t *)data, size}); }
void eepromChanged() { if (!preview_) out("E " + hex(EEPROM.data, sizeof EEPROM.data)); }
static void unhex(const char *text, uint8_t *d, size_t n) {
  for (size_t i = 0; i < n && text[0] && text[1]; i++, text += 2) d[i] = (uint8_t)std::stoi(std::string(text, 2), nullptr, 16);
}
// Hands the memory that survives a reset to the server, which starts a fresh copy with it.
static void pressReset() {
  std::string all;
  for (auto [d, n] : kept()) all += hex(d, n);
  out("R " + all);
  while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
}
static void restore() {
  if (const char *e = getenv("SIM_EEPROM")) unhex(e, EEPROM.data, sizeof EEPROM.data);
  const char *k = getenv("SIM_NOINIT");
  for (auto [d, n] : kept()) {
    if (!k) break;
    unhex(k, d, n);
    k += std::min(strlen(k), n * 2);
  }
}

static void flush(bool force = false) {
  if (pending_.empty()) return;
  auto t = Clock::now();
  if (!force && t - lastEmit_ < std::chrono::milliseconds(8)) return;
  lastEmit_ = t;
  if (force || pending_ != sent_) out("F " + std::to_string(now_ / 1000) + " " + pending_);
  sent_ = pending_;
  pending_.clear();
}
static void reanchor() { anchorReal_ = Clock::now(); anchorVirt_ = now_; anchorSpeed_ = speed_; }

static void pace() {
  while (true) {
    if (reset_) pressReset();
    if (paused_ && step_ <= 0) {
      flush(true);
      std::this_thread::sleep_for(std::chrono::milliseconds(8));
      reanchor();
      continue;
    }
    if (anchorSpeed_ != speed_) reanchor();
    double real = std::chrono::duration<double, std::micro>(Clock::now() - anchorReal_).count();
    double ahead = (double)(now_ - anchorVirt_) / anchorSpeed_ - real;
    if (ahead < -200000) reanchor();  // the computer slept; don't race to catch up
    flush(paused_);  // while stepping, report even unchanged frames
    if (ahead < 1000) return;
    std::this_thread::sleep_for(std::chrono::microseconds((int64_t)std::min(ahead, 8000.0)));
  }
}
void advance(uint64_t us) {
  while (us) {
    uint64_t chunk = std::min<uint64_t>(us, 4000);  // so long delays still react to the controls
    now_ += chunk;
    us -= chunk;
    if (preview_ && now_ > previewEnd_) { if (!sent_.empty()) out("F 0 " + sent_); _exit(0); }
    if (reset_) pressReset();
    if (!ready_) continue;
    if (paused_ && step_ > 0) step_ -= (int64_t)chunk;
    static uint64_t lastPace = 0;
    if (now_ - lastPace >= 500) { lastPace = now_; pace(); }
  }
}
static void commands() {
  std::string line, cmd;
  while (std::getline(std::cin, line)) {
    std::istringstream in(line);
    double v = 0;
    in >> cmd >> v;
    if (cmd == "pause") { step_ = 0; paused_ = v != 0; }
    else if (cmd == "step") step_ = (int64_t)v;
    else if (cmd == "speed") { if (v > 0) speed_ = v; }
    else if (cmd == "pattern") pattern_ = (int)v;
    else if (cmd == "reset") reset_ = true;
  }
  _exit(0);  // the server went away
}
}  // namespace sim

void CFastLED::show() {
  while (sim::now_ - lastShow < minMicros) sim::advance(minMicros - (sim::now_ - lastShow));
  lastShow = sim::now_;
  std::vector<uint8_t> wire;
  for (auto *s : strips)
    for (int i = 0; i < s->count; i++) {
      CRGB c = s->data[i].scale8(s->correction);
      wire.push_back(c[(s->order >> 6) & 3]);
      wire.push_back(c[(s->order >> 3) & 3]);
      wire.push_back(c[s->order & 3]);
    }
  sim::pending_ = std::to_string(bright) + " " + sim::hex(wire.data(), wire.size());
  if (sim::preview_) {
    static int best = 0;
    int lit = 0;
    for (uint8_t v : wire) lit += v;
    if (lit > best) { best = lit; sim::sent_ = sim::pending_; }
  }
  sim::advance(wire.size() * 10);  // 1.25us per bit on the wire
}

int main() {
  srand((unsigned)std::chrono::system_clock::now().time_since_epoch().count());
  sim::preview_ = getenv("SIM_PREVIEW") != nullptr;
  if (!sim::preview_) sim::restore();
  if (!sim::preview_) std::thread(sim::commands).detach();
  setup();
  if (sim::preview_) sim::previewEnd_ = sim::now_ + 1200000;
  sim::reanchor();
  sim::ready_ = !sim::preview_;
  if (sim::ready_) sim::flush(true);
#ifdef SIM_PATTERNS
  int shown = -1;
#endif
  while (true) {
#ifdef SIM_PATTERNS
    int want = sim::pattern_;
    if (want >= 0 && want < SIM_PATTERNS) current = want;
    if ((int)current != shown) { shown = current; sim::out("P " + std::to_string(shown)); }
#endif
    loop();
    sim::advance(4);
  }
}
