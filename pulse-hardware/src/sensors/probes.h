#pragma once
// pH module (PH-4502C type, Po via divider on PIN_PH) and EC board (PIN_EC), read by the ESP32 ADC.
// Values stay NAN (sent as null) until the *_CALIBRATED flags in include/calibration.h are set.

#include <math.h>

namespace probes {

struct Sample {
  float ph     = NAN;
  float ecMsCm = NAN;   // compensated to 25 degC
  float phMv   = NAN;   // raw voltages: printed for the calibration log
  float ecMv   = NAN;
};

bool begin();
Sample read(float waterTempC);   // water temperature is used for compensation

}  // namespace probes
