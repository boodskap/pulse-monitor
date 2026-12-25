// Runs the sketch itself, with a pretend sensor, finger, screen and button: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

#include "pulse_monitor.ino"

uint32_t fakeMs = 0;
bool fakeButtonDown = false, fakeLatch = false, fakeUsb = false;
uint16_t failuresInARow = 0, fakeBatteryMv = 4000;
FakeWire Wire;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

struct Event { uint32_t at; std::function<void()> what; };
static std::vector<Event> events;
static std::string seen;  // every text that was on the screen
void delay(uint32_t ms) {
  for (; ms > 0; ms--) {
    fakeMs++;
    while (!events.empty() && events.front().at <= fakeMs) {
      const auto what = events.front().what;
      events.erase(events.begin());
      what();
    }
    if (screen.shown.size() && (seen.size() < screen.shown.size() || seen.compare(seen.size() - screen.shown.size(), std::string::npos, screen.shown))) seen += screen.shown;
  }
}
static void after(uint32_t ms, std::function<void()> what) { events.push_back({fakeMs + ms, what}); }
static void press(uint32_t ms, uint32_t length = 60) {
  after(ms, [] { fakeButtonDown = fakeLatch = true; });
  after(ms + length, [] { fakeButtonDown = false; });
}
static void finger(uint32_t ms, bool in) { after(ms, [in] { Wire.inTunnel = in; }); }

// Rests as sensor_node.h does. Returns true when the sketch wants to report.
static bool rest(uint32_t ms) {
  const uint32_t start = fakeMs;
  while (fakeMs - start < ms) {
    if (reportNow()) return true;
    delay(SLEEP_STEP_MS);
  }
  return false;
}
static sensorlink::Report report(bool heard) {
  sensorlink::Report r;
  measure(r, 25);
  if (!heard) failuresInARow++;
  reported(heard);
  return r;
}
static bool shows(const char* text) { return screen.shown.find(text) != std::string::npos; }
static bool showed(const char* text) { return seen.find(text) != std::string::npos; }
static void startAgain() {
  rest(40000);
  events.clear();
  seen.clear();
  Wire.inTunnel = false;
  Wire.finger = Finger();
  failuresInARow = 0;
}
static bool off() { return !screen.on && !Wire.on && !Wire.lit(); }

int main() {
  setup();
  CHECK(off() && !rest(5000));
  {
    const sensorlink::Report r = report(true);  // the usual report has no reading
    CHECK(!r.values.find(sensorlink::kPulse) && !r.values.find(sensorlink::kOxygen));
    CHECK(r.values.get(sensorlink::kSensorFault, 9) == 0 && off());
  }

  // A usual check, with a press so short that only the chip saw it
  press(130, 20);
  finger(3000, true);
  CHECK(rest(60000));
  CHECK(showed("Put a finger in") && showed("Hold still") && shows("Sending...") && shows("Not a medical device"));
  CHECK(fakeMs < 30000 && !Wire.lit());
  {
    const sensorlink::Report r = report(true);
    CHECK(abs(r.values.get(sensorlink::kPulse, 0) - 72) <= 1);
    CHECK(abs(r.values.get(sensorlink::kOxygen, 0) - 958) <= 15);
    CHECK(!r.values.find(sensorlink::kAlarm) && r.values.get(sensorlink::kCount, 0) == 1);
    CHECK(shows("|Sent|"));
  }
  CHECK(!rest(29000) && screen.on);
  CHECK(!rest(3000) && off());
  CHECK(!report(true).values.find(sensorlink::kPulse));  // told once only

  // Outside the limits, and out of reach: kept for ten minutes, then dropped
  startAgain();
  Wire.finger.pulse = 135;
  press(100);
  finger(1000, true);
  CHECK(rest(60000) && shows("Outside your limits"));
  CHECK(report(false).values.get(sensorlink::kAlarm, 0) == 1 && shows("Not sent yet"));
  CHECK(rest(1000));
  CHECK(report(false).values.get(sensorlink::kPulse, 0) > 130);
  delay(SEND_WITHIN_MS);
  CHECK(!rest(1000));
  CHECK(!report(true).values.find(sensorlink::kPulse));

  // Nobody puts a finger in; the button stops a check; the finger leaves half way
  startAgain();
  press(100);
  after(29000, [] { CHECK(screen.on && Wire.lit()); });
  CHECK(!rest(33000) && off());
  startAgain();
  press(100);
  finger(1000, true);
  press(8000);
  CHECK(!rest(9000) && off());
  startAgain();
  press(100);
  finger(1000, true);
  finger(9000, false);
  finger(12000, true);
  CHECK(rest(60000));
  CHECK(abs(report(true).values.get(sensorlink::kPulse, 0) - 72) <= 1);

  // A finger that never gives a clear signal
  startAgain();
  Wire.finger.restless = 5;
  press(100);
  finger(1000, true);
  CHECK(!rest(70000) && showed("No clear reading") && showed("Get help, don't wait."));
  CHECK(!rest(40000) && off());

  // A finger that comes and goes: the lights still go out after two minutes
  startAgain();
  press(100);
  for (int i = 0; i < 40; i++) finger(1000 + 4000 * i, i % 2 == 0);
  CHECK(!rest(121000) && !Wire.lit() && showed("No clear reading"));

  // No measuring on USB power, also when the cable comes in the middle, and none on a low battery
  startAgain();
  fakeUsb = true;
  press(100);
  CHECK(!rest(1000) && shows("Unplug the cable") && !Wire.lit());
  fakeUsb = false;
  startAgain();
  press(100);
  finger(1000, true);
  after(6000, [] { fakeUsb = true; });
  CHECK(!rest(7000) && shows("Unplug the cable") && !Wire.lit());
  fakeUsb = false;
  startAgain();
  fakeBatteryMv = 3450;
  press(100);
  CHECK(!rest(1000) && shows("Battery low") && !Wire.lit());
  fakeBatteryMv = 4000;

  // The sensor is missing, or stops half way
  startAgain();
  Wire.connected = false;
  press(100);
  CHECK(rest(1000) && shows("Sensor fault"));
  CHECK(report(true).values.get(sensorlink::kSensorFault, 0) == 1);
  CHECK(!rest(1000));
  Wire.connected = true;
  startAgain();
  press(100);
  finger(1000, true);
  after(8000, [] { Wire.connected = false; });
  CHECK(rest(20000) && shows("Sensor fault") && !report(true).values.find(sensorlink::kPulse));
  Wire.connected = true;

  // A button that is stuck starts one check and not one after the other
  startAgain();
  after(100, [] { fakeButtonDown = fakeLatch = true; });
  CHECK(!rest(35000) && off());
  CHECK(!rest(60000) && off());
  fakeButtonDown = false;

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
