#ifndef INCECTCONFIG_H
#define INCECTCONFIG_H

// =====================================================
// INSECT REPELLER - HARDWARE & TIMING CONFIGURATION
// Board: ESP8266 (NodeMCU / ESP-12E)
// =====================================================

// ---------- GPIO PINS ----------
#define SERVO_PIN                   D6
#define ULTRASONIC_TRIG_PIN         D5

// ---------- SERVO ----------
#define SERVO_MIN_ANGLE             0
#define SERVO_MAX_ANGLE             180
#define SERVO_START_ANGLE           0
#define SERVO_STEP_SIZE             5
#define SERVO_STEP_DELAY_MS         10

// ---------- ULTRASONIC TRIG SWEEP ----------
#define ULTRASONIC_MIN_INTERVAL_MS  70
#define ULTRASONIC_MAX_INTERVAL_MS  500
#define ULTRASONIC_INTERVAL_STEP_MS 10
#define ULTRASONIC_LOW_US           2
#define ULTRASONIC_HIGH_US          10

// ---------- TASK PRIORITIES (higher number = runs first) ----------
#define PRIO_CONTROL                6
#define PRIO_SERVO                  5
#define PRIO_BLYNK_RUN              4
#define PRIO_BLYNK_STATUS           3
#define PRIO_WIFI                   2
#define PRIO_BLYNK_CONNECT          2
#define PRIO_GOOGLE                 1
#define PRIO_DEBUG                  0

// ---------- TASK PERIODS ----------
#define TASK_CONTROL_MS             2UL
#define TASK_SERVO_MS               5UL
#define TASK_BLYNK_RUN_MS           2UL
#define TASK_BLYNK_STATUS_MS        2000UL
#define TASK_WIFI_CHECK_MS          10000UL
#define TASK_BLYNK_CONNECT_MS       5000UL
#define TASK_DEBUG_MS               5000UL

// ---------- BLYNK ----------
#define BLYNK_CONNECT_TIMEOUT_MS    3000UL

// ---------- GOOGLE SHEET ----------
#define GOOGLE_UPLOAD_INTERVAL_MS   15000UL
#define GOOGLE_HTTP_TIMEOUT_MS      4000
#define GOOGLE_MAX_BACKOFF_MS       60000UL
#define GOOGLE_MIN_FREE_HEAP        20000
#define GOOGLE_MAX_DEFER_MS         10000UL

// ---------- DEVICE ----------
#define DEVICE_ID                   "INSECT-01"

#endif