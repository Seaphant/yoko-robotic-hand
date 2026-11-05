/**
 * YOKO — Motor control
 * ESP32 LEDC PWM with per-channel slew-rate limiting to reduce
 * mechanical shock and inrush current on direction changes.
 */

#include "motor_control.h"
#include "policy.h"

static_assert(PWM_MAX_DUTY == YOKO_PWM_MAX_DUTY, "policy duty");
static_assert(PWM_RATE_LIMIT_DELTA == YOKO_PWM_RATE_LIMIT_DELTA, "policy slew");

static int current_duty[FINGER_COUNT];
static int target_duty[FINGER_COUNT];

void motor_control_init(void) {
  for (int i = 0; i < FINGER_COUNT; i++) {
    ledcSetup(LEDC_CHANNELS[i], PWM_FREQ_HZ, PWM_RESOLUTION_BITS);
    ledcAttachPin(PWM_PINS[i], LEDC_CHANNELS[i]);
    ledcWrite(LEDC_CHANNELS[i], 0);
    current_duty[i] = 0;
    target_duty[i] = 0;
  }
}

void motor_control_set_duty(int channel, int duty) {
  if (channel < 0 || channel >= FINGER_COUNT) return;
  target_duty[channel] = yoko_clamp_duty(duty);
}

int motor_control_get_duty(int channel) {
  if (channel < 0 || channel >= FINGER_COUNT) return 0;
  return current_duty[channel];
}

void motor_control_update(void) {
  for (int i = 0; i < FINGER_COUNT; i++) {
    current_duty[i] = yoko_step_duty(current_duty[i], target_duty[i],
                                     PWM_RATE_LIMIT_DELTA);

    ledcWrite(LEDC_CHANNELS[i], current_duty[i]);
  }
}

void motor_control_stop_all(void) {
  for (int i = 0; i < FINGER_COUNT; i++) {
    target_duty[i] = 0;
    current_duty[i] = 0;
    ledcWrite(LEDC_CHANNELS[i], 0);
  }
}
