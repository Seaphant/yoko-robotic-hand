/**
 * Pure control decisions shared by the ESP32 firmware and the host checks.
 * Constants match firmware/include/config.h. This header includes nothing
 * from Arduino, so gcc can compile it.
 */

#ifndef YOKO_POLICY_H
#define YOKO_POLICY_H

#define YOKO_PWM_MAX_DUTY            255
#define YOKO_PWM_RATE_LIMIT_DELTA    10
#define YOKO_SAFETY_THRESHOLD_MA     1500
#define YOKO_SAFETY_DEBOUNCE_COUNT   5
#define YOKO_FSR_GRIP_STOP           2048
#define YOKO_FSR_EMA_ALPHA           200
#define YOKO_ADC_MAX_COUNTS          4095
#define YOKO_ADC_REF_MV              3300
#define YOKO_SENSE_MV_PER_A          2000

static inline int yoko_clamp_duty(int duty)
{
    if (duty < 0)
        return 0;
    if (duty > YOKO_PWM_MAX_DUTY)
        return YOKO_PWM_MAX_DUTY;
    return duty;
}

/* Move at most `delta` counts toward target. Never overshoots. */
static inline int yoko_step_duty(int current, int target, int delta)
{
    int diff = target - current;

    if (diff > delta)
        return current + delta;
    if (diff < -delta)
        return current - delta;
    return target;
}

/*
 * One safety sample. `over` is current >= threshold.
 * Returns the new debounce count. Sets *latched when the count reaches `limit`.
 * Caller must not call this while a fault is already latched.
 */
static inline int yoko_debounce(int counter, int over, int limit, int *latched)
{
    if (over) {
        counter++;
        if (counter >= limit)
            *latched = 1;
    } else {
        counter = 0;
    }
    return counter;
}

/* filtered = alpha/256 * filtered + (256-alpha)/256 * raw */
static inline int yoko_ema(int filtered, int raw, int alpha)
{
    return (int)(((long)alpha * filtered + (long)(256 - alpha) * raw) / 256L);
}

/* 12-bit counts -> mA through the 0.1 ohm, 20x sense path (2000 mV/A). */
static inline int yoko_counts_to_mA(int counts)
{
    long millivolts = ((long)counts * YOKO_ADC_REF_MV) / YOKO_ADC_MAX_COUNTS;
    return (int)((millivolts * 1000L) / YOKO_SENSE_MV_PER_A);
}

static inline int yoko_grip_stop(int filtered)
{
    return filtered >= YOKO_FSR_GRIP_STOP;
}

#endif
