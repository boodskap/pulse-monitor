// What the small screen shows: 128 x 64 dots, SSD1306, on D6 (SDA) and D7 (SCL).
#pragma once
#include <U8g2lib.h>
#include <Wire.h>
#include <stdio.h>

#include "pulse_logic.h"

constexpr uint8_t PIN_SDA = D6, PIN_SCL = D7;

// A 1.3 inch module usually has an SH1106 in place of the SSD1306: change that word here.
// Is the picture upside down in your case? Change U8G2_R0 to U8G2_R2.
U8G2_SSD1306_128X64_NONAME_F_HW_I2C screen(U8G2_R0, U8X8_PIN_NONE);

inline void drawCentred(int y, const char* text) { screen.drawStr((128 - screen.getStrWidth(text)) / 2, y, text); }

inline void showMessage(const char* title, const char* line1, const char* line2 = "", const char* line3 = "") {
  screen.clearBuffer();
  screen.setFont(u8g2_font_helvB10_tr);
  drawCentred(13, title);
  screen.setFont(u8g2_font_helvR08_tr);
  drawCentred(32, line1);
  drawCentred(46, line2);
  drawCentred(60, line3);
  screen.sendBuffer();
}

// The last seconds of the pulse, so that people see that it is at work. Not for judging a heart.
class Trace {
 public:
  void clear() { count_ = 0; }
  void add(uint32_t ir) {
    const float light = static_cast<float>(ir);
    if (count_ == 0) steady_ = smooth_ = light;
    steady_ += (light - steady_) / 100;
    smooth_ += (light - smooth_) / 5;
    if (count_ < 60000) count_++;
    if (count_ % 3) return;
    for (int i = 0; i < kWide - 1; i++) dots_[i] = dots_[i + 1];
    dots_[kWide - 1] = steady_ - smooth_;  // less light is more blood, so it goes up with each beat
  }
  void draw(int top, int height) const {
    const int have = count_ / 3 < kWide ? count_ / 3 : kWide;
    if (have < 2) return;
    float least = dots_[kWide - have], most = least;
    for (int i = kWide - have; i < kWide; i++) {
      if (dots_[i] < least) least = dots_[i];
      if (dots_[i] > most) most = dots_[i];
    }
    const float span = most - least > 20 ? most - least : 20;
    int before = 0;
    for (int i = kWide - have; i < kWide; i++) {
      const int y = top + height - 1 - static_cast<int>((dots_[i] - least) / span * (height - 1));
      if (i > kWide - have) screen.drawLine(i - 1, before, i, y);
      before = y;
    }
  }

 private:
  static constexpr int kWide = 128;
  float dots_[kWide] = {};
  float steady_ = 0, smooth_ = 0;
  uint32_t count_ = 0;
};

inline void showMeasuring(const Trace& trace, int percent, Problem problem) {
  screen.clearBuffer();
  screen.setFont(u8g2_font_helvB10_tr);
  const char* words = "Hold still";
  if (problem == Problem::kWeak) words = "Weak signal";
  screen.drawStr(0, 12, words);
  screen.drawFrame(88, 3, 40, 8);
  screen.drawBox(90, 5, 36 * percent / 100, 4);
  trace.draw(18, 28);
  screen.setFont(u8g2_font_helvR08_tr);
  drawCentred(61, problem == Problem::kWeak ? "Warm the finger" : problem == Problem::kNone ? "Rest your hand, stay still" : "Press lightly, don't move");
  screen.sendBuffer();
}

enum class Sending : uint8_t { kNever, kWaiting, kSent, kNotYet };

inline void showReading(const Reading& r, bool outside, Sending sending) {
  char text[16];
  screen.clearBuffer();
  screen.setFont(u8g2_font_helvR08_tr);
  screen.drawStr(0, 8, "Pulse");
  screen.drawStr(57, 8, "Oxygen, rough");
  screen.setFont(u8g2_font_helvB18_tr);
  snprintf(text, sizeof(text), "%d", r.pulse);
  screen.drawStr(0, 28, text);
  snprintf(text, sizeof(text), "%d%%", r.oxygen);
  screen.drawStr(57, 28, text);
  screen.setFont(u8g2_font_helvR08_tr);
  // It never says that a reading is good: it can't know that
  if (outside) drawCentred(41, "Outside your limits.");
  drawCentred(52, outside ? "Unwell? Get help now." : "Not a medical device");
  const char* sent = sending == Sending::kWaiting ? "Sending..." : sending == Sending::kSent ? "Sent" : sending == Sending::kNotYet ? "Not sent yet" : "Not sent, only shown here";
  drawCentred(63, sent);
  screen.sendBuffer();
}
