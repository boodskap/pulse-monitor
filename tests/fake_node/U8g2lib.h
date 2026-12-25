// A pretend screen that keeps the words it was last sent.
#pragma once
#include <string>

#include "Wire.h"

constexpr int U8G2_R0 = 0, U8X8_PIN_NONE = 255;
constexpr int u8g2_font_helvB12_tr = 0, u8g2_font_helvR08_tr = 0, u8g2_font_helvB10_tr = 0, u8g2_font_helvB18_tr = 0;
struct U8G2_SSD1306_128X64_NONAME_F_HW_I2C {
  U8G2_SSD1306_128X64_NONAME_F_HW_I2C(int, int) {}
  std::string drawn, shown;
  bool on = false;
  void begin() { Wire.begin(); }
  void setPowerSave(int save) { on = !save; }
  void clearBuffer() { drawn.clear(); }
  void sendBuffer() { if (Wire.on) shown = drawn; }
  void setFont(int) {}
  int getStrWidth(const char* s) { return static_cast<int>(strlen(s)) * 5; }
  void drawStr(int, int, const char* s) { drawn += s; drawn += '|'; }
  void drawFrame(int, int, int, int) {}
  void drawBox(int, int, int, int) {}
  void drawLine(int, int, int, int) {}
};
