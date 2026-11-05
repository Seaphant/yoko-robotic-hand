/**
 * YOKO — Safety / over-current protection
 * Reads bus current via shunt resistor + INA180 amplifier on ADC1.
 * Debounces the threshold to avoid false trips from motor inrush,
 * then latches a fault and kills all PWM outputs.
 */

#include "safety.h"
#include "motor_control.h"
#include "logging.h"
#include "policy.h"

static_assert(SAFETY_CURRENT_THRESHOLD_MA == YOKO_SAFETY_THRESHOLD_MA, "policy trip");
static_assert(SAFETY_DEBOUNCE_COUNT == YOKO_SAFETY_DEBOUNCE_COUNT, "policy debounce");
static_assert(ADC_MAX_COUNTS == YOKO_ADC_MAX_COUNTS, "policy adc");
static_assert(ADC_REF_MV == YOKO_ADC_REF_MV, "policy ref");
static_assert(CURRENT_SENSE_MV_PER_A == YOKO_SENSE_MV_PER_A, "policy sense");

static volatile int fault_flag;
static volatile int debounce_counter;

void safety_init(void) {
  fault_flag = 0;
  debounce_counter = 0;
  pinMode(CURRENT_SENSE_PIN, INPUT);
  analogReadResolution(12);
}

int safety_read_current_mA(void) {
  return yoko_counts_to_mA(analogRead(CURRENT_SENSE_PIN));
}

void safety_update(void) {
  if (fault_flag) return;

  int current = safety_read_current_mA();

  int latched = fault_flag;
  debounce_counter = yoko_debounce(debounce_counter,
                                   current >= SAFETY_CURRENT_THRESHOLD_MA,
                                   SAFETY_DEBOUNCE_COUNT, &latched);
  if (latched && !fault_flag) {
    fault_flag = 1;
    motor_control_stop_all();
    logging_debug("FAULT: %d mA exceeded %d mA threshold",
                  current, SAFETY_CURRENT_THRESHOLD_MA);
    logging_state("safety_cutoff");
  }
}

int safety_in_fault(void) {
  return fault_flag;
}

void safety_clear_fault(void) {
  int current = safety_read_current_mA();
  if (current >= SAFETY_CURRENT_THRESHOLD_MA) {
    logging_debug("Cannot clear fault: current still %d mA", current);
    return;
  }
  fault_flag = 0;
  debounce_counter = 0;
  logging_state("safety_clear");
}
