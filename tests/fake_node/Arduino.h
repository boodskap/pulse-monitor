// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, D0 = 0, D6 = 6, D7 = 7 };
extern uint32_t fakeMs;
extern bool fakeButtonDown, fakeLatch, fakeUsb;
void delay(uint32_t ms);
inline uint32_t millis() { return fakeMs; }
inline int digitalRead(uint8_t) { return fakeButtonDown ? LOW : HIGH; }

// The few names of the chip that the sketch uses
static const uint32_t g_ADigitalPinMap[] = {2, 3, 28, 29, 4, 5, 43, 44};
enum { NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW };
inline void nrf_gpio_cfg_sense_input(uint32_t, int, int) {}
inline bool nrf_gpio_pin_latch_get(uint32_t) { return fakeLatch; }
inline void nrf_gpio_pin_latch_clear(uint32_t) { fakeLatch = fakeButtonDown; }
constexpr uint32_t POWER_USBREGSTATUS_VBUSDETECT_Msk = 1;
struct FakePower { uint32_t USBREGSTATUS; };
inline FakePower* fakePower() { static FakePower p; p.USBREGSTATUS = fakeUsb; return &p; }
#define NRF_POWER fakePower()
