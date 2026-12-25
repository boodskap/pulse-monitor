// Finds the pulse and the oxygen ratio in the light that comes back from a finger. No Arduino code,
// so it is tested on a computer: tests/run.sh
//
// The idea: with each heartbeat a little more blood flows into the finger, and a little less light
// comes back. How often that happens is the pulse. Blood without oxygen takes more red light, so the
// size of the red wave against the infrared wave tells the oxygen.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

constexpr int RATE_HZ = 100;  // samples a second, as max30102.h sets them

enum class Problem : uint8_t { kNone, kWeak, kMoving, kOxygenUnclear };

struct Estimate {
  Problem problem = Problem::kMoving;
  float pulse = 0;      // beats a minute
  float ratio = 0;      // R, the red wave over the infrared wave, each against its own steady light
  float perfusion = 0;  // height of the infrared wave, in % of the steady light
};

// The last ten seconds of light
class Window {
 public:
  static constexpr int kSize = 10 * RATE_HZ;
  void clear() { count_ = next_ = 0; }
  bool full() const { return count_ == kSize; }
  int count() const { return count_; }
  void add(uint32_t red, uint32_t ir) {
    red_[next_] = red;
    ir_[next_] = ir;
    next_ = (next_ + 1) % kSize;
    if (count_ < kSize) count_++;
  }

  // Only when full()
  Estimate estimate() {
    Estimate e;
    const float redSteady = waves(red_, redWave_);
    const float irSteady = waves(ir_, irWave_);
    float irPower = 0, redPower = 0, both = 0, firstHalf = 0;
    for (int i = 0; i < kWaves; i++) {
      irPower += irWave_[i] * irWave_[i];
      redPower += redWave_[i] * redWave_[i];
      both += irWave_[i] * redWave_[i];
      if (i == kWaves / 2) firstHalf = irPower;
    }
    if (irSteady <= 0 || redSteady <= 0 || irPower <= 0 || redPower <= 0) return e;
    e.perfusion = 100 * 2.83f * sqrtf(irPower / kWaves) / irSteady;
    if (e.perfusion < kLeastPerfusion) return e.problem = Problem::kWeak, e;
    // A real pulse is small, and as strong at the end as at the start
    const float secondHalf = irPower - firstHalf;
    if (e.perfusion > kMostPerfusion || firstHalf > 4 * secondHalf || secondHalf > 4 * firstHalf) return e;

    const float period = beat();
    if (period <= 0) {
      if (e.perfusion < 4 * kLeastPerfusion) e.problem = Problem::kWeak;  // only breathing and noise
      return e;
    }
    e.pulse = 60.0f * RATE_HZ / period;
    e.ratio = both / irPower * irSteady / redSteady;
    // Red and infrared have to swing together, or one of them is noise
    const float together = both / sqrtf(irPower * redPower);
    e.problem = together >= kLeastTogether ? Problem::kNone : Problem::kOxygenUnclear;
    return e;
  }

 private:
  static constexpr int kTrend = 75;   // samples on each side for the steady light: 1.5 s in all
  static constexpr int kSmooth = 4;   // samples on each side against noise: 0.09 s in all
  static constexpr int kWaves = kSize - 2 * kTrend;
  static constexpr int kShortest = RATE_HZ * 60 / 220, kLongest = RATE_HZ * 60 / 30;  // 220 and 30 beats a minute
  static constexpr float kLeastPerfusion = 0.1f, kMostPerfusion = 12;
  static constexpr float kLeastAlike = 0.88f, kLeastTogether = 0.9f;
  static constexpr float kMostDoubt = 0.6f;

  uint32_t red_[kSize] = {}, ir_[kSize] = {};
  float redWave_[kWaves] = {}, irWave_[kWaves] = {}, alike_[kLongest + 2] = {};
  int count_ = 0, next_ = 0;

  // Takes the steady light away, and returns its average
  float waves(const uint32_t* from, float* out) const {
    auto at = [&](int i) { return static_cast<int64_t>(from[(next_ + i) % kSize]); };
    int64_t trend = 0, smooth = 0, all = 0;
    for (int i = 0; i <= 2 * kTrend; i++) trend += at(i);
    for (int i = kTrend - kSmooth; i <= kTrend + kSmooth; i++) smooth += at(i);
    for (int i = 0; i < kSize; i++) all += at(i);
    for (int i = 0; i < kWaves; i++) {
      out[i] = static_cast<float>(smooth) / (2 * kSmooth + 1) - static_cast<float>(trend) / (2 * kTrend + 1);
      if (i == kWaves - 1) break;
      const int middle = i + kTrend;
      trend += at(middle + kTrend + 1) - at(middle - kTrend);
      smooth += at(middle + kSmooth + 1) - at(middle - kSmooth);
    }
    return static_cast<float>(all) / kSize;
  }

  // The time from one beat to the next, in samples, or 0 if the wave does not repeat itself. Shifts
  // the wave against itself and looks where it fits best.
  float beat() {
    float best = 0;
    for (int shift = kShortest - 1; shift <= kLongest + 1; shift++) {
      float product = 0, a = 0, b = 0;
      for (int i = 0; i + shift < kWaves; i++) {
        product += irWave_[i] * irWave_[i + shift];
        a += irWave_[i] * irWave_[i];
        b += irWave_[i + shift] * irWave_[i + shift];
      }
      alike_[shift] = a > 0 && b > 0 ? product / sqrtf(a * b) : 0;
      if (peak(shift - 1) && alike_[shift - 1] > best) best = alike_[shift - 1];
    }
    if (best < kLeastAlike) return 0;
    // It fits after two beats as well, so take the first shift that is nearly as good as the best
    for (int shift = kShortest; shift <= kLongest; shift++) {
      if (!peak(shift) || alike_[shift] < 0.9f * best) continue;
      // It also fits quite well after half that time? Then it may be two beats, so give no pulse at all
      // rather than half of the real one.
      for (int half = shift * 2 / 5; half <= shift * 3 / 5; half++) {
        if (peak(half) && alike_[half] > kMostDoubt) return 0;
      }
      const float before = alike_[shift - 1], here = alike_[shift], after = alike_[shift + 1];
      const float bend = before - 2 * here + after;
      return shift + (bend < 0 ? 0.5f * (before - after) / bend : 0);
    }
    return 0;
  }
  bool peak(int shift) const {
    return shift >= kShortest && shift <= kLongest && alike_[shift] > alike_[shift - 1] && alike_[shift] >= alike_[shift + 1];
  }
};

struct Reading {
  int pulse;   // beats a minute
  int oxygen;  // percent, 70 to 100
};

// How the numbers are worked out, and what the sensor should do. From config.h.
struct Optics {
  float a, b, c;
  uint8_t ledStart, ledLeast, ledMost;
  uint32_t fingerCounts;
};

// One spot check: from an empty tunnel to a reading that stayed the same for a few seconds.
class SpotCheck {
 public:
  enum class State : uint8_t { kNoFinger, kMeasuring, kDone };
  explicit SpotCheck(const Optics& optics) : optics_(optics) { begin(); }

  // For the next finger
  void begin() {
    led_[0] = led_[1] = optics_.ledStart;
    state_ = State::kNoFinger;
    problem_ = Problem::kNone;
    restart();
  }

  State state() const { return state_; }
  Problem problem() const { return problem_; }       // why it takes longer, for the screen
  const Reading& reading() const { return reading_; }  // when kDone
  uint8_t redLed() const { return led_[0]; }
  uint8_t irLed() const { return led_[1]; }
  int percent() const {
    const int done = window_.count() * 75 / Window::kSize + agreed_ * 25 / kAgree;
    return done < 100 ? done : 100;
  }

  void restart() {
    window_.clear();
    settle_ = sinceLook_ = agreed_ = 0;
  }

  // Returns true if the lights need another current: see redLed() and irLed().
  bool add(uint32_t red, uint32_t ir) {
    if (state_ == State::kDone) return false;
    // What a finger sends back grows with the light, so compare it at the same current
    if (static_cast<uint64_t>(ir) * optics_.ledStart < static_cast<uint64_t>(optics_.fingerCounts) * led_[1]) {
      const bool changed = led_[0] != optics_.ledStart || led_[1] != optics_.ledStart;
      state_ = State::kNoFinger;
      problem_ = Problem::kNone;
      led_[0] = led_[1] = optics_.ledStart;
      restart();
      return changed;
    }
    if (state_ == State::kNoFinger) {
      state_ = State::kMeasuring;
      restart();
    }
    if (settle_ < kSettle) {
      if (++settle_ < kSettle) return false;
      const bool redChanged = adjust(led_[0], red), irChanged = adjust(led_[1], ir);
      if (redChanged || irChanged) return restart(), true;
      return false;
    }
    if (red >= kTooBright || ir >= kTooBright) return restart(), false;
    window_.add(red, ir);
    if (!window_.full() || ++sinceLook_ < RATE_HZ) return false;
    sinceLook_ = 0;
    look(window_.estimate());
    return false;
  }

 private:
  static constexpr int kSettle = RATE_HZ * 3 / 2;
  static constexpr int kAgree = 4;  // looks, a second apart, that have to agree
  static constexpr uint32_t kTooBright = 255000;

  Optics optics_;
  uint8_t led_[2];
  State state_ = State::kNoFinger;
  Problem problem_ = Problem::kNone;
  Window window_;
  int settle_ = 0, sinceLook_ = 0, agreed_ = 0;
  float pulses_[kAgree] = {}, oxygens_[kAgree] = {};
  Reading reading_ = {};

  // Brings the steady light to the middle of what the sensor can measure
  bool adjust(uint8_t& led, uint32_t counts) const {
    if (counts > 60000 && counts < 210000) return false;
    float wanted = led * 130000.0f / (counts ? counts : 1);
    if (wanted < optics_.ledLeast) wanted = optics_.ledLeast;
    if (wanted > optics_.ledMost) wanted = optics_.ledMost;
    const uint8_t next = static_cast<uint8_t>(wanted);
    if (next == led) return false;
    led = next;
    return true;
  }

  void look(const Estimate& e) {
    problem_ = e.problem;
    const float oxygen = optics_.a * e.ratio * e.ratio + optics_.b * e.ratio + optics_.c;
    // Below 70 % and far above 100 % the formula means nothing, so it is no reading at all
    if (problem_ == Problem::kNone && (oxygen < 70 || oxygen > 104 || e.ratio <= 0)) problem_ = Problem::kOxygenUnclear;
    if (problem_ != Problem::kNone) {
      agreed_ = 0;
      return;
    }
    for (int i = 0; i < agreed_; i++) {
      if (fabsf(pulses_[i] - e.pulse) > 6 || fabsf(oxygens_[i] - oxygen) > 3) {
        agreed_ = 0;
        problem_ = Problem::kMoving;
        return;
      }
    }
    pulses_[agreed_] = e.pulse;
    oxygens_[agreed_++] = oxygen;
    if (agreed_ < kAgree) return;
    float pulseSum = 0, oxygenSum = 0;
    for (int i = 0; i < kAgree; i++) pulseSum += pulses_[i], oxygenSum += oxygens_[i];
    reading_.pulse = static_cast<int>(lroundf(pulseSum / kAgree));
    reading_.oxygen = static_cast<int>(lroundf(oxygenSum / kAgree));
    if (reading_.oxygen > 100) reading_.oxygen = 100;
    state_ = State::kDone;
  }
};

struct Limits {
  int lowPulse, highPulse, lowOxygen;
  bool outside(const Reading& r) const { return r.pulse < lowPulse || r.pulse > highPulse || r.oxygen < lowOxygen; }
};

// Makes single presses out of what the pin says. latched: it was down since the last look.
class PressFinder {
 public:
  bool look(bool latched, bool down, uint32_t now) {
    const bool wasDown = down_;
    down_ = down;
    if (wasDown || !(latched || down)) return false;
    if (any_ && now - lastAt_ < 300) return false;  // the switch bounces
    any_ = true;
    lastAt_ = now;
    return true;
  }

 private:
  bool down_ = false, any_ = false;
  uint32_t lastAt_ = 0;
};
