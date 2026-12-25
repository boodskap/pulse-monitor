// A pretend I2C bus with a pretend MAX30102 on it.
#pragma once
#include <deque>

#include "Arduino.h"
#include "signals.h"

struct FakeWire {
  bool on = false, connected = true, inTunnel = false;
  Finger finger;
  uint8_t regs[256] = {};
  uint32_t sampledAt = 0;
  std::deque<uint32_t> fifo;  // red, infrared, red, infrared...
  uint8_t readAt = 0, writeAt = 0, lost = 0;
  bool lit() const { return regs[9] == 3; }

  void setPins(uint8_t, uint8_t) {}
  void begin() { on = true; }
  void end() { on = false; }

  void run() {  // a sample every 10 ms
    if (!lit()) sampledAt = fakeMs;
    for (; sampledAt + 10 <= fakeMs; sampledAt += 10) {
      uint32_t red = 400, ir = 400;
      if (inTunnel) finger.light(regs[0x0C], regs[0x0D], red, ir);
      if (fifo.size() >= 62) {
        fifo.pop_front(), fifo.pop_front();
        readAt = (readAt + 1) & 31;
        if (lost < 31) lost++;
      }
      fifo.push_back(red), fifo.push_back(ir);
      writeAt = (writeAt + 1) & 31;
    }
  }

  uint8_t address = 0, reg = 0;
  int written = 0;
  std::deque<uint8_t> incoming;
  void beginTransmission(uint8_t a) { address = a, written = 0; }
  void write(uint8_t value) {
    run();
    if (written++ == 0) { reg = value; return; }
    if (address != 0x57 || !connected) return;
    if (reg == 9 && value == 0x40) { memset(regs, 0, sizeof(regs)); return; }
    if (reg == 4) writeAt = value, fifo.clear();
    else if (reg == 5) lost = value;
    else if (reg == 6) readAt = value;
    else regs[reg] = value;
  }
  uint8_t endTransmission(bool = true) {
    if (!on) std::abort();  // the real one would wait for ever
    return address == 0x57 && connected ? 0 : 2;
  }
  uint8_t requestFrom(uint8_t, size_t count) {
    if (!on || count > 63) std::abort();
    if (!connected) return 0;
    run();
    for (size_t i = 0; i < count; i++) {
      if (reg == 7) {
        if (i % 3 == 0) {
          const uint32_t v = fifo.empty() ? 0 : fifo.front();
          if (!fifo.empty()) fifo.pop_front();
          incoming.push_back(v >> 16), incoming.push_back(v >> 8), incoming.push_back(v);
          if (i % 6 == 3) readAt = (readAt + 1) & 31;
        }
      } else {
        incoming.push_back(reg == 0xFF ? 0x15 : reg == 4 ? writeAt : reg == 5 ? lost : reg == 6 ? readAt : regs[reg]);
      }
    }
    return static_cast<uint8_t>(count);
  }
  int read() {
    if (incoming.empty()) return -1;
    const int v = incoming.front();
    incoming.pop_front();
    return v;
  }
};
extern FakeWire Wire;
