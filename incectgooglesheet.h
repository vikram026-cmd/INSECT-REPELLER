#ifndef INCECT_GOOGLE_SHEET_H
#define INCECT_GOOGLE_SHEET_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include "incectconfig.h"
#include "incectseceret.h"
#include "incectservo.h"
#include "incectultrasonic.h"

inline bool uploadInsectReading(InsectServo& servo, InsectUltrasonic& ultrasonic) {
    if (WiFi.status() != WL_CONNECTED) return false;
    if (ESP.getFreeHeap() < GOOGLE_MIN_FREE_HEAP) {
        Serial.println(F("[SHEET] Low heap; upload skipped."));
        return false;
    }

    char payload[256];
    snprintf(payload, sizeof(payload),
        "{\"token\":\"%s\",\"device_id\":\"%s\",\"servo\":%d,"
        "\"ultrasonic\":%s,\"ultrasonic_status\":%d}",
        GOOGLE_API_TOKEN, DEVICE_ID,
        servo.getCurrentAngle(),
        ultrasonic.isEnabled() ? "true" : "false",
        ultrasonic.getStatusPercent());

    bool ok = false;
    {
        BearSSL::WiFiClientSecure client;
        client.setInsecure();                 // use a trust anchor for production
        client.setTimeout(GOOGLE_HTTP_TIMEOUT_MS);

        HTTPClient https;
        https.setTimeout(GOOGLE_HTTP_TIMEOUT_MS);
        https.setReuse(false);
        https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

        if (https.begin(client, GOOGLE_SCRIPT_URL)) {
            https.addHeader(F("Content-Type"), F("application/json"));
            const int httpCode = https.POST((uint8_t*)payload, strlen(payload));
            String response;
            if (httpCode > 0) response = https.getString();
            Serial.printf("[SHEET] HTTP %d\n", httpCode);

            // Apps Script runs doPost() first, then answers 302. So 302 = saved.
            ok = (httpCode == 302) ||
                 (httpCode >= 200 && httpCode < 300 &&
                  response.indexOf("\"success\":true") >= 0);
            https.end();
        } else {
            Serial.println(F("[SHEET] begin failed"));
        }
    }
    return ok;
}

#endif