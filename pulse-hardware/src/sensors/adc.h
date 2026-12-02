#pragma once
// ESP32 built-in ADC, used for the analog probe boards (pH, later EC).
// analogReadMilliVolts() applies the chip's factory (eFuse) calibration.
//
// Only ADC1 pins (GPIO 32-39) work while Wi-Fi is on: ADC2 is used by the radio.
// Most accurate between ~150 mV and ~2450 mV (pH 4-8 through the divider is ~1.6-2.0 V).

namespace adc {

void begin(int pin);      // no-op if pin < 0
float readMv(int pin);    // averaged millivolts, or NAN if pin < 0

}  // namespace adc
