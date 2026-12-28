#ifndef INCECT_BLYNK_H
#define INCECT_BLYNK_H

// Define these BEFORE including the Blynk library
#define BLYNK_TEMPLATE_ID "TMPL3SyWaefqT"
#define BLYNK_TEMPLATE_NAME "incectreppler"

#include <Arduino.h>
#include <BlynkSimpleEsp8266.h>

#include "incectrtos.h"
#include "incectservo.h"
#include "incectultrasonic.h"

static InsectServo* blynkServo = nullptr;
static InsectUltrasonic* blynkUltrasonic = nullptr;

// Last values pushed to the dashboard (so we only write on change)
static int lastSentV0 = -1;
static int lastSentV2 = -1;

inline void bindInsectBlynk(InsectServo& servo, InsectUltrasonic& ultrasonic) {
    blynkServo = &servo;
    blynkUltrasonic = &ultrasonic;
}

// V0 - Servo angle: only POSTS a command. The control task applies it.
BLYNK_WRITE(V0) {
    InsectCommand cmd;
    cmd.type = CMD_SERVO;
    cmd.value = param.asInt();
    insectCmdQueue.send(cmd);
    Serial.printf("[BLYNK] V0 received: %d\n", (int)cmd.value);
}

// V2 - Ultrasonic ON/OFF: only POSTS a command.
BLYNK_WRITE(V2) {
    InsectCommand cmd;
    cmd.type = CMD_ULTRASONIC;
    cmd.value = param.asInt() == 1 ? 1 : 0;
    insectCmdQueue.send(cmd);
    Serial.printf("[BLYNK] V2 received: %d\n", (int)cmd.value);
}

// Dashboard synchronization after connection
BLYNK_CONNECTED() {
    lastSentV0 = -1;
    lastSentV2 = -1;
    Blynk.syncVirtual(V0, V2);   // ask the server for the last slider/switch values
}

inline void publishInsectBlynkStatus() {
    if (!Blynk.connected()) return;

    if (blynkUltrasonic != nullptr) {
        Blynk.virtualWrite(V1, blynkUltrasonic->getStatusPercent());

        const int us = blynkUltrasonic->isEnabled() ? 1 : 0;
        if (us != lastSentV2 && insectCmdQueue.waiting() == 0) {
            Blynk.virtualWrite(V2, us);
            lastSentV2 = us;
        }
    }

    // Write the servo angle only once it has settled, and only when it changed.
    if (blynkServo != nullptr && !blynkServo->isMoving() &&
        insectCmdQueue.waiting() == 0) {
        const int a = blynkServo->getCurrentAngle();
        if (a != lastSentV0) {
            Blynk.virtualWrite(V0, a);
            lastSentV0 = a;
        }
    }
}

#endif