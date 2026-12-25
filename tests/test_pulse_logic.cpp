// The calculation, with pretend fingers. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#include "../firmware/pulse_monitor/config.h"
#include "../firmware/pulse_monitor/pulse_logic.h"
#include "signals.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static SpotCheck check(Optics{OXYGEN_A, OXYGEN_B, OXYGEN_C, LED_START, LED_LEAST, LED_MOST, FINGER_COUNTS});

// Runs a check. Returns the seconds until the reading, or 0 without one after a minute.
static double run(Finger f) {
  check.begin();
  for (int i = 1; i <= 60 * RATE_HZ; i++) {
    uint32_t red, ir;
    f.light(check.redLed(), check.irLed(), red, ir);
    check.add(red, ir);
    CHECK(check.redLed() <= LED_MOST && check.irLed() <= LED_MOST);
    if (check.state() == SpotCheck::State::kDone) return i / 100.0;
  }
  return 0;
}
static double formula(double r) { return OXYGEN_A * r * r + OXYGEN_B * r + OXYGEN_C; }

int main() {
  // Every pulse, with every oxygen ratio that the formula allows. This checks the arithmetic only:
  // how well the formula fits a real finger is not known.
  int cases = 0;
  double worstPulse = 0, worstOxygen = 0, slowest = 0;
  for (double pulse : {38., 45., 52., 60., 72., 85., 100., 120., 140., 165., 190.}) {
    for (double ratio : {0.38, 0.5, 0.7, 0.9, 1.15}) {
      for (uint32_t seed = 1; seed <= 4; seed++) {
        Finger f;
        f.pulse = pulse;
        f.ratio = ratio;
        f.seed = seed * 7919;
        const double took = run(f);
        cases++;
        CHECK(took > 0);
        if (took == 0) { std::printf("  no reading at %.0f, R %.2f\n", pulse, ratio); continue; }
        const double pulseOff = fabs(check.reading().pulse - pulse), oxygenOff = fabs(check.reading().oxygen - fmin(100, formula(ratio)));
        if (pulseOff > worstPulse) worstPulse = pulseOff;
        if (oxygenOff > worstOxygen) worstOxygen = oxygenOff;
        if (took > slowest) slowest = took;
      }
    }
  }
  std::printf("%d pretend fingers: pulse off by at most %.1f, oxygen by %.1f, longest check %.1f s\n", cases, worstPulse, worstOxygen, slowest);
  CHECK(worstPulse <= 3 && worstOxygen <= 1.5 && slowest < 25);

  // Much and little light: the lights adjust themselves
  for (double steady : {32000., 60000., 200000., 260000.}) {
    Finger f;
    f.steady = steady;
    CHECK(run(f) > 0);
    CHECK(abs(check.reading().pulse - 72) <= 2);
  }

  // No finger, cold finger, movement, one color missing: never a number
  { Finger f; f.steady = 3000; CHECK(run(f) == 0 && check.state() == SpotCheck::State::kNoFinger); }
  { Finger f; f.height = 0; CHECK(run(f) == 0 && check.problem() == Problem::kWeak); }
  { Finger f; f.ratio = 1.6; CHECK(run(f) == 0 && check.problem() == Problem::kOxygenUnclear); }
  { Finger f; f.ratio = 0; f.noise = 60; CHECK(run(f) == 0); }
  int shown = 0, wrong = 0;
  for (uint32_t seed = 1; seed <= 400; seed++) {
    Finger f;
    f.seed = seed * 104729;
    f.restless = 0.05 * (1 + seed % 40);  // from hardly to a lot
    if (run(f) == 0) continue;
    shown++;
    if (abs(check.reading().pulse - 72) > 5 || fabs(check.reading().oxygen - formula(f.ratio)) > 4) wrong++;
  }
  std::printf("400 restless fingers: %d readings, %d of them wrong\n", shown, wrong);
  int invented = 0;
  for (uint32_t seed = 1; seed <= 200; seed++) {
    Finger f;  // no heartbeat at all, only movement
    f.seed = seed * 15485863;
    f.height = 0;
    f.restless = 3;
    if (run(f) > 0) invented++;
  }
  std::printf("200 fingers without a pulse, moving: %d invented readings\n", invented);
  CHECK(wrong == 0 && invented == 0);
  // An irregular heartbeat gives no reading rather than a wrong one
  int irregular = 0, irregularWrong = 0;
  for (uint32_t seed = 1; seed <= 50; seed++) {
    Finger f;
    f.seed = seed * 32452843;
    f.uneven = 0.05 + 0.006 * seed;
    if (run(f) == 0) continue;
    irregular++;
    if (abs(check.reading().pulse - 72) > 12) irregularWrong++;
  }
  std::printf("50 irregular heartbeats: %d readings, %d of them far off\n", irregular, irregularWrong);
  CHECK(irregularWrong == 0);

  // Taking the finger out starts again
  {
    Finger f;
    check.begin();
    uint32_t red, ir;
    for (int i = 0; i < 1000; i++) f.light(31, 31, red, ir), check.add(red, ir);
    CHECK(check.state() == SpotCheck::State::kMeasuring && check.percent() > 50);
    check.add(900, 900);
    CHECK(check.state() == SpotCheck::State::kNoFinger && check.percent() == 0);
  }

  const Limits limits = {50, 120, 94};
  CHECK(!limits.outside(Reading{72, 97}) && !limits.outside(Reading{50, 94}) && !limits.outside(Reading{120, 100}));
  CHECK(limits.outside(Reading{49, 97}) && limits.outside(Reading{121, 97}) && limits.outside(Reading{72, 93}));

  PressFinder p;
  CHECK(p.look(true, true, 1000) && !p.look(true, true, 1100) && !p.look(false, false, 1200));
  CHECK(!p.look(true, false, 1250));  // bounce
  CHECK(p.look(true, false, 1700));   // a press between two looks

  std::printf(failures ? "%d checks failed\n" : "Logic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
