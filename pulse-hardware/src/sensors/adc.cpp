#include "adc.h"

#include <Arduino.h>
#include <math.h>

namespace adc {

namespace {

// The ESP32 ADC is noisy (Wi-Fi bursts, supply ripple), so each reading
// averages many samples. Takes ~130 ms, irrelevant at a 30 min interval.
constexpr int SAMPLES          = 64;
constexpr int SAMPLE_DELAY_MS  = 2;

void sortSmall(float *v, int n) {
  for (int i = 1; i < n; i++) {
    const float x = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > x) { v[j + 1] = v[j]; j--; }
    v[j + 1] = x;
  }
}

}  // namespace

void begin(int pin) {
  if (pin < 0) return;
  analogSetPinAttenuation(pin, ADC_11db);   // full range, ~0-3.1 V
  Serial.printf("ADC: GPIO %d ready, now %.0f mV\n", pin, readMv(pin));
}

float readMv(int pin) {
  if (pin < 0) return NAN;

  float s[SAMPLES];
  for (int i = 0; i < SAMPLES; i++) {
    s[i] = (float)analogReadMilliVolts(pin);
    delay(SAMPLE_DELAY_MS);
  }
  // Trimmed mean: drop the lowest and highest quarter, average the middle half.
  sortSmall(s, SAMPLES);
  float sum = 0;
  for (int i = SAMPLES / 4; i < SAMPLES - SAMPLES / 4; i++) sum += s[i];
  return sum / (SAMPLES - 2 * (SAMPLES / 4));
}

}  // namespace adc
