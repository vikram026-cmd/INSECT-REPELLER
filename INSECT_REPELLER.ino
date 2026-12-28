
#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "incectconfig.h"
#include "incectseceret.h"     
#include "incectrtos.h"
#include "incectservo.h"
#include "incectultrasonic.h"
#include "incectblynk.h"
#include "incectgooglesheet.h"

InsectRTOS rtos;
InsectServo servo;
InsectUltrasonic ultrasonic;

int tidGoogle = -1;
uint32_t googleBackoffMs = 0;
uint32_t googleDeferStart = 0;

// ---------------- TASKS ----------------

void taskControl() {
    InsectCommand cmd;
    while (insectCmdQueue.receive(cmd)) {
        switch (cmd.type) {
            case CMD_SERVO:
                servo.moveTo((int)cmd.value);
                Serial.printf("[CTRL] servo target = %d\n", servo.getTargetAngle());
                break;
            case CMD_ULTRASONIC:
                ultrasonic.setEnabled(cmd.value != 0);
                Serial.printf("[CTRL] ultrasonic = %d\n", (int)cmd.value);
                break;
        }
    }
}

void taskServo() {
    servo.update();
}

void taskBlynkRun() {
    if (Blynk.connected()) Blynk.run();
}

void taskBlynkStatus() {
    publishInsectBlynkStatus();
}

void taskWifi() {
    if (WiFi.status() == WL_CONNECTED) return;
    Serial.println(F("[WIFI] Not connected, retrying..."));
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void taskBlynkConnect() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (Blynk.connected()) return;
    Serial.println(F("[BLYNK] Connecting..."));
    if (Blynk.connect(BLYNK_CONNECT_TIMEOUT_MS)) {
        Serial.println(F("[BLYNK] Connected"));
    }
}

void taskGoogle() {
    if (WiFi.status() != WL_CONNECTED) return;

    if (servo.isMoving()) {
        if (googleDeferStart == 0) googleDeferStart = millis();
        if (millis() - googleDeferStart < GOOGLE_MAX_DEFER_MS) return;
    }
    googleDeferStart = 0;

    const bool ok = uploadInsectReading(servo, ultrasonic);

    if (ok) {
        googleBackoffMs = 0;
    } else {
        googleBackoffMs = googleBackoffMs == 0
            ? GOOGLE_UPLOAD_INTERVAL_MS
            : min<uint32_t>(googleBackoffMs * 2, GOOGLE_MAX_BACKOFF_MS);
    }
    rtos.delayTask(tidGoogle, GOOGLE_UPLOAD_INTERVAL_MS + googleBackoffMs);
}

void taskDebug() {
    Serial.printf("[SYS] heap=%u wifi=%d blynk=%d servo=%d->%d us=%d(%d%%) bursts=%u\n",
        ESP.getFreeHeap(),
        WiFi.status() == WL_CONNECTED,
        Blynk.connected(),
        servo.getCurrentAngle(),
        servo.getTargetAngle(),
        ultrasonic.isEnabled(),
        ultrasonic.getStatusPercent(),
        (unsigned)ultrasonic.getBurstCount());
    rtos.printStats();
}

// ---------------- SETUP / LOOP ----------------

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println(F("\n[BOOT] Insect Repeller (mini RTOS)"));

    servo.begin();
    servo.selfTest();          // servo must visibly sweep once at boot
    ultrasonic.begin();
    bindInsectBlynk(servo, ultrasonic);

    WiFi.mode(WIFI_STA);
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Blynk.config(BLYNK_AUTH_TOKEN);

    rtos.createTask("control",       taskControl,      TASK_CONTROL_MS,           PRIO_CONTROL);
    rtos.createTask("servo",         taskServo,        TASK_SERVO_MS,             PRIO_SERVO);
    rtos.createTask("blynk_run",     taskBlynkRun,     TASK_BLYNK_RUN_MS,         PRIO_BLYNK_RUN);
    rtos.createTask("blynk_status",  taskBlynkStatus,  TASK_BLYNK_STATUS_MS,      PRIO_BLYNK_STATUS);
    rtos.createTask("wifi",          taskWifi,         TASK_WIFI_CHECK_MS,        PRIO_WIFI);
    rtos.createTask("blynk_connect", taskBlynkConnect, TASK_BLYNK_CONNECT_MS,     PRIO_BLYNK_CONNECT);
    tidGoogle = rtos.createTask("google", taskGoogle,  GOOGLE_UPLOAD_INTERVAL_MS, PRIO_GOOGLE);
    rtos.createTask("debug",         taskDebug,        TASK_DEBUG_MS,             PRIO_DEBUG);
}

void loop() {
    rtos.run();
}