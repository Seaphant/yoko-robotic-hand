/**
 * YOKO — FSR sensor driver
 * Reads force-sensitive resistors on each fingertip via ESP32 ADC.
 * Applies exponential moving average (EMA) to reject noise from motor PWM
 * coupling and contact bounce.
 */

#include "sensors.h"
#include "policy.h"

static_assert(FSR_EMA_ALPHA == YOKO_FSR_EMA_ALPHA, "policy ema");
static_assert(FSR_GRIP_STOP_THRESHOLD == YOKO_FSR_GRIP_STOP, "policy grip");

static int fsr_raw[FINGER_COUNT];
static int fsr_filtered[FINGER_COUNT];

void sensors_init(void) {
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  for (int i = 0; i < FINGER_COUNT; i++) {
    pinMode(FSR_PINS[i], INPUT);
    fsr_raw[i] = 0;
    fsr_filtered[i] = 0;
  }

  /* Prime the filter with a few initial reads */
  for (int warmup = 0; warmup < 8; warmup++) {
    for (int i = 0; i < FINGER_COUNT; i++) {
      fsr_raw[i] = analogRead(FSR_PINS[i]);
      fsr_filtered[i] = fsr_raw[i];
    }
  }
}

int sensors_read_fsr(int channel) {
  if (channel < 0 || channel >= FINGER_COUNT) return -1;
  return fsr_filtered[channel];
}

void sensors_update(void) {
  for (int i = 0; i < FINGER_COUNT; i++) {
    fsr_raw[i] = analogRead(FSR_PINS[i]);

    fsr_filtered[i] = yoko_ema(fsr_filtered[i], fsr_raw[i], FSR_EMA_ALPHA);
  }
}

int sensors_grip_stop_triggered(void) {
  for (int i = 0; i < FINGER_COUNT; i++) {
    if (yoko_grip_stop(fsr_filtered[i])) return 1;
  }
  return 0;
}
