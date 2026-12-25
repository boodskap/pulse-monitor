// A pretend finger: the light that a heartbeat leaves, with breathing, noise and movement.
#pragma once
#include <math.h>
#include <stdint.h>

struct Finger {
  double pulse = 72;      // beats a minute
  double ratio = 0.5;     // R: 0.5 is about 96 % with the example formula
  double steady = 120000; // counts at 31 steps of light
  double height = 1.0;    // infrared wave, in % of the steady light
  double noise = 15;      // counts
  double breath = 0.3;    // slow drift, in %
  double restless = 0;    // random movement, in %
  double uneven = 0.02;   // how much the time between beats changes

  double phase = 0, drift = 0, length = 1, time = 0;
  uint32_t seed = 1;
  double chance() { seed = seed * 1664525 + 1013904223; return (seed >> 8) / 16777216.0 - 0.5; }

  // Light at the sensor for one moment. led: current in steps
  void light(int redLed, int irLed, uint32_t& red, uint32_t& ir) {
    time += 0.01;
    phase += pulse / 60 * 0.01 * length;
    if (phase >= 1) phase -= 1, length = 1 + 2 * uneven * chance();
    // A steep rise, a slow fall, and the small second bump
    const double beat = exp(-pow((phase - 0.18) / 0.09, 2)) + 0.45 * exp(-pow((phase - 0.45) / 0.13, 2));
    drift = drift * 0.995 + restless * chance() * 0.6;
    const double slow = breath / 100 * sin(2 * M_PI * 0.25 * time) + drift / 100;
    auto one = [&](double share, int led) {
      double counts = steady * led / 31 * (1 - share * height / 100 * beat + slow) + noise * 2 * chance();
      return static_cast<uint32_t>(counts < 0 ? 0 : counts > 262143 ? 262143 : counts);
    };
    red = one(ratio, redLed);
    ir = one(1, irLed);
  }
};
