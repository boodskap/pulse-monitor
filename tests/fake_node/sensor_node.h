// Stands in for the shared sensor_node.h.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t failuresInARow, fakeBatteryMv;
inline int32_t setting(uint8_t code) {
  for (const sensorlink::Item& item : PRODUCT_SETTINGS) if (item.code == code) return item.value;
  return 0;
}
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
