// The MAX30102 sensor: a red and an infrared light, and an eye for what comes back. On the same two
// wires as the screen.
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "config.h"

class Max30102 {
 public:
  // Looks for the chip. The bus has to be on.
  bool present() { return read(0xFF) == 0x15; }

  bool start(uint8_t redLed, uint8_t irLed) {
    if (!present()) return false;
    write(0x09, 0x40);  // reset
    for (int i = 0; i < 20 && (read(0x09) & 0x40); i++) delay(5);
    write(0x08, 0x50);  // averages of 4 samples, and new ones push out the oldest
    write(0x0A, 0x2F);  // 4096 nA, 400 samples a second, 411 us of light, 18 bits: 100 averages a second
    lights(redLed, irLed);
    flush();
    write(0x09, 0x03);  // red and infrared
    return read(0x09) == 0x03;
  }
  void lights(uint8_t redLed, uint8_t irLed) {
    write(0x0C, RED_FIRST ? redLed : irLed);
    write(0x0D, RED_FIRST ? irLed : redLed);
  }
  // Lights off, under 1 uA in the chip. The regulators on its board take more.
  bool sleep() { return write(0x09, 0x80); }

  struct Sample { uint32_t red, ir; };
  // Fetches up to `room` samples. Returns how many, or -1 if some were lost or the chip is silent.
  int fetch(Sample* out, int room) {
    const int writeAt = read(0x04), lost = read(0x05), readAt = read(0x06);
    if (writeAt < 0 || lost < 0 || readAt < 0) return -1;
    if (lost > 0) return flush(), -1;
    int ready = (writeAt - readAt) & 31;
    if (ready > room) ready = room;
    for (int done = 0; done < ready;) {
      const int now = ready - done < 8 ? ready - done : 8;  // the board's I2C buffer holds 64 bytes
      Wire.beginTransmission(kAddress);
      Wire.write(static_cast<uint8_t>(0x07));
      if (Wire.endTransmission(false) != 0) return -1;
      if (Wire.requestFrom(kAddress, static_cast<uint8_t>(now * 6)) != now * 6) return -1;
      for (int i = 0; i < now; i++) {
        const uint32_t first = three(), second = three();
        out[done].red = RED_FIRST ? first : second;
        out[done++].ir = RED_FIRST ? second : first;
      }
    }
    return ready;
  }

 private:
  static constexpr uint8_t kAddress = 0x57;

  void flush() {
    write(0x04, 0);
    write(0x05, 0);
    write(0x06, 0);
  }
  uint32_t three() {
    uint32_t value = 0;
    for (int i = 0; i < 3; i++) value = value << 8 | static_cast<uint8_t>(Wire.read());
    return value & 0x3FFFF;
  }
  bool write(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(kAddress);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
  }
  int read(uint8_t reg) {
    Wire.beginTransmission(kAddress);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return -1;
    if (Wire.requestFrom(kAddress, static_cast<uint8_t>(1)) != 1) return -1;
    return Wire.read();
  }
};
