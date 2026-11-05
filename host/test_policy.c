#include "policy.h"

#include <stdio.h>

static int failed;

static void check(const char *name, int passed)
{
    printf("%s %s\n", passed ? "PASS" : "FAIL", name);
    if (!passed)
        failed = 1;
}

int main(void)
{
    int duty = 0;
    int steps;

    for (steps = 0; steps < 30; steps++)
        duty = yoko_step_duty(duty, 100, YOKO_PWM_RATE_LIMIT_DELTA);
    check("slew reaches 100 without passing it", duty == 100);

    duty = 0;
    duty = yoko_step_duty(duty, 255, YOKO_PWM_RATE_LIMIT_DELTA);
    check("one tick moves at most 10 counts", duty == 10);

    duty = 50;
    duty = yoko_step_duty(duty, 0, YOKO_PWM_RATE_LIMIT_DELTA);
    check("slew down moves at most 10 counts", duty == 40);

    check("duty clamps at 0 and 255",
          yoko_clamp_duty(-4) == 0 && yoko_clamp_duty(300) == 255);

    int counter = 0;
    int latched = 0;
    int sample;
    for (sample = 0; sample < YOKO_SAFETY_DEBOUNCE_COUNT - 1; sample++)
        counter = yoko_debounce(counter, 1, YOKO_SAFETY_DEBOUNCE_COUNT, &latched);
    check("four overcurrent samples do not latch", latched == 0 && counter == 4);

    counter = yoko_debounce(counter, 0, YOKO_SAFETY_DEBOUNCE_COUNT, &latched);
    check("one sample under the threshold clears the count",
          counter == 0 && latched == 0);

    counter = 0;
    latched = 0;
    for (sample = 0; sample < YOKO_SAFETY_DEBOUNCE_COUNT; sample++)
        counter = yoko_debounce(counter, 1, YOKO_SAFETY_DEBOUNCE_COUNT, &latched);
    check("fifth overcurrent sample latches", latched == 1);

    check("full-scale ADC is 1650 mA", yoko_counts_to_mA(4095) == 1650);
    check("zero counts is 0 mA", yoko_counts_to_mA(0) == 0);
    check("1500 mA is the trip point the log used", YOKO_SAFETY_THRESHOLD_MA == 1500);

    check("EMA holds a constant", yoko_ema(1000, 1000, YOKO_FSR_EMA_ALPHA) == 1000);
    int smoothed = yoko_ema(0, 2560, YOKO_FSR_EMA_ALPHA);
    check("EMA with alpha 200 moves partway", smoothed == 560);

    check("grip stop is at 2048",
          yoko_grip_stop(2047) == 0 && yoko_grip_stop(2048) == 1);

    return failed;
}
