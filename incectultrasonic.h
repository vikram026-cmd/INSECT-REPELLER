#ifndef INCECT_ULTRASONIC_H
#define INCECT_ULTRASONIC_H

#include <Arduino.h>
#include <Ticker.h>
#include "incectconfig.h"

// Timer-driven TRIG bursts: keeps running even while WiFi/HTTPS code is waiting.
class InsectUltrasonic {
private:
    volatile bool enabled = false;
    bool increasingInterval = true;
    volatile int intervalMs = ULTRASONIC_MIN_INTERVAL_MS;
    volatile uint32_t burstCount = 0;
    Ticker ticker;

    static void thunk(InsectUltrasonic* self) { self->burst(); }

    void burst() {
        if (!enabled) return;

        digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
        delayMicroseconds(ULTRASONIC_LOW_US);
        digitalWrite(ULTRASONIC_TRIG_PIN, HIGH);
        delayMicroseconds(ULTRASONIC_HIGH_US);
        digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
        burstCount++;

        // Sweep interval: 70 -> 500 -> 70 ms
        if (increasingInterval) {
            intervalMs += ULTRASONIC_INTERVAL_STEP_MS;
            if (intervalMs >= ULTRASONIC_MAX_INTERVAL_MS) {
                intervalMs = ULTRASONIC_MAX_INTERVAL_MS;
                increasingInterval = false;
            }
        } else {
            intervalMs -= ULTRASONIC_INTERVAL_STEP_MS;
            if (intervalMs <= ULTRASONIC_MIN_INTERVAL_MS) {
                intervalMs = ULTRASONIC_MIN_INTERVAL_MS;
                increasingInterval = true;
            }
        }
        ticker.once_ms(intervalMs, thunk, this);
    }

public:
    void begin() {
        pinMode(ULTRASONIC_TRIG_PIN, OUTPUT);
        digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
    }

    void setEnabled(bool state) {
        if (state == enabled) return;
        enabled = state;
        if (enabled) {
            ticker.once_ms(1, thunk, this);
        } else {
            ticker.detach();
            digitalWrite(ULTRASONIC_TRIG_PIN, LOW);
        }
    }

    bool isEnabled() const { return enabled; }
    int getIntervalMs() const { return intervalMs; }
    uint32_t getBurstCount() const { return burstCount; }

    int getStatusPercent() const {
        if (!enabled) return 0;
        const long span = ULTRASONIC_MAX_INTERVAL_MS - ULTRASONIC_MIN_INTERVAL_MS;
        if (span <= 0) return 100;
        long value = 100L * (ULTRASONIC_MAX_INTERVAL_MS - intervalMs) / span;
        return constrain((int)value, 0, 100);
    }

    // Kept so old code still compiles. The timer does the work now.
    void update() {}
};

#endif