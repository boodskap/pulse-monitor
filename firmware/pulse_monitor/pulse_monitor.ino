// Pulse and oxygen monitor: press the button, put a finger into the tunnel, and read the numbers.
// For a Seeed XIAO nRF52840 with a Wio-SX1262 radio, a MAX30102 sensor, a small screen and a button.
//
// AN UNCERTIFIED PROOF OF CONCEPT, NOT A MEDICAL DEVICE. The oxygen reading is not calibrated.
// Nobody should wait with getting help, or change a treatment, because of what it shows.
#include "sensor_node.h"

#include "max30102.h"
#include "pulse_logic.h"
#include "screen.h"

constexpr uint8_t PIN_BUTTON = D0;  // to GND

Max30102 sensor;
PressFinder finder;
// These two are too large for the stack
SpotCheck check(Optics{OXYGEN_A, OXYGEN_B, OXYGEN_C, LED_START, LED_LEAST, LED_MOST, FINGER_COUNTS});
Trace trace;
bool screenOn = false, readingShown = false;
uint32_t shownAt = 0;

// The last reading, until the receiver has it
struct {
  bool waiting = false, inReport = false, outside = false;
  Reading reading = {};
  uint32_t at = 0;
} last;
uint16_t checks = 0;       // readings since the battery was put in
bool sensorFault = false, tellFault = false;

void busOn() { Wire.begin(); }
void busOff() { Wire.end(); }

void switchOn() {
  if (!screenOn) busOn();
  screenOn = true;
  screen.setPowerSave(0);
}
void switchOff() {
  if (!screenOn) return;
  sensor.sleep();
  screen.clearBuffer();
  screen.sendBuffer();
  screen.setPowerSave(1);
  busOff();
  screenOn = false;
}

void prepareSensor() {
  nrf_gpio_cfg_sense_input(g_ADigitalPinMap[PIN_BUTTON], NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  Wire.setPins(PIN_SDA, PIN_SCL);
  screen.begin();
  screen.setPowerSave(1);
  sensor.sleep();
  busOff();
  nrf_gpio_pin_latch_clear(g_ADigitalPinMap[PIN_BUTTON]);
}

// The chip remembers a press by itself, also while the radio is busy, and it costs no battery.
bool pressed() {
  const uint32_t pin = g_ADigitalPinMap[PIN_BUTTON];
  const bool latched = nrf_gpio_pin_latch_get(pin);
  nrf_gpio_pin_latch_clear(pin);
  return finder.look(latched, digitalRead(PIN_BUTTON) == LOW, millis());
}

// Nobody should touch the sensor while a charger is connected, so it does not measure then.
bool onUsbPower() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

void leaveMessage() { shownAt = millis(); }

// From the press of the button to a reading, or to a message that says why there is none
void spotCheck() {
  last.waiting = false;  // a new check takes the place of one that was not sent
  readingShown = false;
  switchOn();
  if (onUsbPower()) {
    showMessage("Unplug the cable", "No readings while", "a charger or computer", "is connected.");
    return leaveMessage();
  }
  if (readBatteryMv() < BATTERY_CHECK_MV) {
    showMessage("Battery low", "Snap the pack out", "and charge it.");
    return leaveMessage();
  }
  check.begin();
  trace.clear();
  sensorFault = !sensor.start(check.redLed(), check.irLed());

  const uint32_t startedAt = millis();
  uint32_t emptySince = millis(), fingerSince = 0, drawnAt = millis() - 1000, dataAt = millis();
  bool finger = false;
  while (!sensorFault && check.state() != SpotCheck::State::kDone) {
    if (pressed()) return switchOff();
    if (onUsbPower()) {
      sensor.sleep();
      showMessage("Unplug the cable", "No readings while", "a charger or computer", "is connected.");
      return leaveMessage();
    }
    Max30102::Sample samples[32];
    const int count = sensor.fetch(samples, 32);
    if (count < 0) {
      check.restart();  // a gap would look like a heartbeat
      trace.clear();
    }
    if (count > 0) dataAt = millis();
    if (millis() - dataAt > 2000) sensorFault = true;
    for (int i = 0; i < count; i++) {
      if (check.add(samples[i].red, samples[i].ir)) {
        sensor.lights(check.redLed(), check.irLed());
        trace.clear();
      } else if (check.state() == SpotCheck::State::kMeasuring) {
        trace.add(samples[i].ir);
      }
    }
    const bool now = check.state() != SpotCheck::State::kNoFinger;
    if (now != finger) {
      finger = now;
      emptySince = fingerSince = millis();
      trace.clear();
    }
    if (!finger && millis() - emptySince >= NO_FINGER_MS) return switchOff();
    const bool tooLong = (finger && millis() - fingerSince >= GIVE_UP_MS) || millis() - startedAt >= LONGEST_MS;
    if (tooLong && check.state() != SpotCheck::State::kDone) {
      sensor.sleep();
      showMessage("No clear reading", "Warm the finger, rest", "and try again. Unwell?", "Get help, don't wait.");
      return leaveMessage();
    }
    if (millis() - drawnAt >= 100) {
      drawnAt = millis();
      if (finger) showMeasuring(trace, check.percent(), check.problem());
      else showMessage("Put a finger in", "Index finger, nail up,", "to the end. Hold still.", "Not a medical device");
    }
    delay(10);
  }
  sensor.sleep();
  if (sensorFault) {
    tellFault = true;
    failuresInARow = 0;
    showMessage("Sensor fault", "Check its wires.", "No reading.");
    return leaveMessage();
  }

  checks++;
  last.reading = check.reading();
  last.outside = Limits{static_cast<int>(setting(sensorlink::kLowPulse)), static_cast<int>(setting(sensorlink::kHighPulse)),
                        static_cast<int>(setting(sensorlink::kLowOxygenPercent))}.outside(last.reading);
  last.at = millis();
  last.waiting = SEND_READINGS;
  failuresInARow = 0;  // send it at once, however long the receiver was away
  showReading(last.reading, last.outside, SEND_READINGS ? Sending::kWaiting : Sending::kNever);
  readingShown = true;
  leaveMessage();
}

// sensor_node.h asks this ten times a second while the monitor rests.
bool reportNow() {
  if (pressed()) spotCheck();
  if (screenOn && millis() - shownAt >= SHOW_RESULT_MS) switchOff();
  if (last.waiting && millis() - last.at >= SEND_WITHIN_MS) last.waiting = false;
  return last.waiting || (tellFault && failuresInARow < 10);
}

void measure(sensorlink::Report& report, float) {
  if (last.waiting && millis() - last.at < SEND_WITHIN_MS) {
    report.values.add(sensorlink::kPulse, last.reading.pulse);
    report.values.add(sensorlink::kOxygen, last.reading.oxygen * 10);
    if (last.outside) report.values.add(sensorlink::kAlarm, 1);
    last.inReport = true;
  } else {
    // The usual report has no reading, so that an old one is never taken for a new one.
    if (!screenOn) busOn();
    sensorFault = !sensor.present();
    if (!screenOn) busOff();
    report.values.add(sensorlink::kSensorFault, sensorFault);
  }
  report.values.add(sensorlink::kCount, checks);
}

void reported(bool delivered) {
  if (delivered && !last.inReport) tellFault = false;
  if (!last.inReport) return;
  last.inReport = false;
  if (delivered) last.waiting = false;
  if (screenOn && readingShown) showReading(last.reading, last.outside, delivered ? Sending::kSent : Sending::kNotYet);
}

void setup() { beginNode(); }
void loop() { runNode(); }
