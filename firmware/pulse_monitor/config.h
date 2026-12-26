// Settings built into this sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from sensor to sensor (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. Codes are in sensor_link.h.
// The three limits are examples and not medical advice. Agree them with a doctor for each person.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kPulseProduct;
constexpr const char* PRODUCT_NAME = "Pulse and oxygen monitor";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 43200},  // the "still here" report while it rests: every 12 hours
    {sensorlink::kLowPulse, 50},
    {sensorlink::kHighPulse, 120},
    {sensorlink::kLowOxygenPercent, 94},
};

// false: readings stay on the screen and are never sent. Home reports are signed but not encrypted,
// so anybody nearby with a LoRa radio could read them.
constexpr bool SEND_READINGS = true;
constexpr uint32_t SEND_WITHIN_MS = 10 * 60 * 1000UL;  // an older reading is dropped, not sent late

// How often the button is looked at while the monitor rests. A shorter press is not missed.
#define SLEEP_STEP_MS 100

constexpr uint32_t NO_FINGER_MS = 30000;   // switches off when no finger comes
constexpr uint32_t GIVE_UP_MS = 60000;     // says "no clear reading" this long after the finger came
constexpr uint32_t LONGEST_MS = 120000;     // ends every check, also when a finger comes and goes
constexpr uint32_t SHOW_RESULT_MS = 30000;

// ---------- The MAX30102 sensor ----------

// On a few boards the two lights are swapped. Then the oxygen never becomes clear: try false.
constexpr bool RED_FIRST = true;
// Current of each light, in steps of 0.2 mA. The monitor finds the right one for each finger, and
// never goes above LED_MOST, which is a quarter of what the chip could do.
constexpr uint8_t LED_START = 31, LED_LEAST = 6, LED_MOST = 63;
// Infrared light that a finger sends back at LED_START, out of 262143. Empty, it must be far less.
constexpr uint32_t FINGER_COUNTS = 25000;
// Oxygen = a * R * R + b * R + c. These are example numbers from the MAX32664D quick start guide by
// Maxim (now Analog Devices). They are NOT calibrated for this case, this sensor board or anybody's
// skin, so a reading can be wrong by an unknown amount.
constexpr float OXYGEN_A = 1.5958422f, OXYGEN_B = -34.659664f, OXYGEN_C = 112.68987f;

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, send nothing until the pack is charged
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
constexpr uint16_t BATTERY_CHECK_MV = 3500;   // below this, no spot check: the sensor's lights need 3.3 V
