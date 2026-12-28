#ifndef INCECT_SERVO_H
#define INCECT_SERVO_H

#include <Arduino.h>
#include <Servo.h>
#include "incectconfig.h"

class InsectServo {
private:
    Servo motor;
    int currentAngle = SERVO_START_ANGLE;
    int targetAngle = SERVO_START_ANGLE;
    unsigned long lastStepMs = 0;

public:
    void begin() {
        motor.attach(SERVO_PIN, 500, 2400);   // wider pulse range, works with more servos
        currentAngle = constrain(SERVO_START_ANGLE, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
        targetAngle = currentAngle;
        motor.write(currentAngle);
    }

    // Blocking test, call once from setup() only.
    void selfTest() {
        Serial.println(F("[SERVO] Self-test..."));
        for (int a = 0; a <= 90; a++) { motor.write(a); delay(10); }
        for (int a = 90; a >= 0; a--) { motor.write(a); delay(10); }
        motor.write(currentAngle);
        Serial.println(F("[SERVO] Self-test done"));
    }

    void moveTo(int angle) {
        targetAngle = constrain(angle, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
    }

    void update() {
        if (currentAngle == targetAngle) return;

        const unsigned long now = millis();
        if (now - lastStepMs < SERVO_STEP_DELAY_MS) return;
        lastStepMs = now;

        if (currentAngle < targetAngle) {
            currentAngle = min(currentAngle + SERVO_STEP_SIZE, targetAngle);
        } else {
            currentAngle = max(currentAngle - SERVO_STEP_SIZE, targetAngle);
        }
        motor.write(currentAngle);
    }

    int getCurrentAngle() const { return currentAngle; }
    int getTargetAngle() const { return targetAngle; }
    bool isMoving() const { return currentAngle != targetAngle; }
};

#endif