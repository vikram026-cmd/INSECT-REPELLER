# INSECT REPELLER – ESP8266

ESP8266 firmware with:
- Smooth servo positioning controlled by Blynk V0.
- Ultrasonic TRIG burst sweep controlled by Blynk V2.
- Ultrasonic activity percentage reported to Blynk V1.
- Periodic telemetry upload to Google Sheets through Google Apps Script.

## Project files

```text
INSECT_REPELLER/
├── incectreppler.ino
├── incectconfig.h
├── incectservo.h
├── incectultrasonic.h
├── incectblynk.h
├── incectgooglesheet.h
├── incectseceret.h
├── incectseceret.example.h
└── README.md
```

## 1. Credentials

1. Open `incectseceret.h`.
2. Replace `YOUR_SSID` and `YOUR_WIFI_PASSWORD` with your Wi-Fi credentials.
3. Replace `YOUR_BLYNK_DEVICE_AUTH_TOKEN` with the Auth Token from your Blynk device.
4. The supplied Google Apps Script URL and API token are already entered.
5. Never commit `incectseceret.h` to a public repository.

For a public Git repository, add this line to `.gitignore`:

```gitignore
incectseceret.h
```

Keep `incectseceret.example.h` in GitHub as the safe template.

## 2. Blynk setup

Template:
- Template ID: `TMPL3SyWaefqT`
- Template name: `incectreppler`

Create these datastreams exactly:

| Virtual pin | Name | Type | Min | Max |
|---|---|---|---:|---:|
| V0 | Servo | Integer | 0 | 180 |
| V1 | Status ultrasonic | Integer | 0 | 100 |
| V2 | UltraSwitch | Integer | 0 | 1 |

Suggested widgets:
- V0: Slider (0–180)
- V1: Gauge or labelled value (0–100)
- V2: Switch (0/1)

V0 controls the servo target angle. V1 reports the calculated activity percentage. V2 enables/disables ultrasonic TRIG bursts.

## 3. Wiring

Default pins:

| Module | ESP8266 pin |
|---|---|
| Servo signal | D6 |
| Ultrasonic TRIG input | D5 |
| Servo GND | GND |
| Ultrasonic GND | GND |

The servo must use a suitable external regulated supply. Join the external supply ground to ESP8266 GND. Do not power a high-current servo from the ESP8266 3.3V pin.

The firmware uses TRIG only, with no ECHO or distance measurement.

**Important:** An HC-SR04 TRIG pin only initiates a ranging burst; it is not an ultrasonic insect-repelling transmitter. A dedicated ultrasonic driver/transducer is required for actual repelling, with a suitable drive circuit and frequency. Do not connect a raw high-power transducer directly to an ESP8266 GPIO.

## 4. Adjustable timing

Edit `incectconfig.h`:

```cpp
#define SERVO_STEP_SIZE             1
#define SERVO_STEP_DELAY_MS         15

#define ULTRASONIC_MIN_INTERVAL_MS  70
#define ULTRASONIC_MAX_INTERVAL_MS  500
#define ULTRASONIC_INTERVAL_STEP_MS 10
```

Servo:
- Increase `SERVO_STEP_DELAY_MS` for slower movement.
- Decrease it for faster movement.
- Keep `SERVO_STEP_SIZE` at 1 for fine movement.

Ultrasonic:
- Interval sweeps 70 → 80 → ... → 500 → ... → 70 ms.
- `ULTRASONIC_HIGH_US` controls the TRIG HIGH pulse width.

## 5. Arduino IDE setup

1. Install ESP8266 board support.
2. Select **NodeMCU 1.0 (ESP-12E Module)** or your matching ESP8266 board.
3. Install libraries:
   - Blynk
   - ESP8266 board package (includes ESP8266WiFi, ESP8266HTTPClient and BearSSL)
   - Servo library compatible with ESP8266
4. Keep all project files in one folder named `INSECT_REPELLER`.
5. Open `incectreppler.ino`.
6. Select the correct COM port and upload.

## 6. Google Sheets fields

The Apps Script expects this JSON:

```json
{
  "token": "YOUR_API_TOKEN",
  "device_id": "INSECT-01",
  "servo": 90,
  "ultrasonic": true,
  "ultrasonic_status": 85
}
```

The `INSECT_DATA` tab should have:

| Timestamp | Device ID | Servo | Ultrasonic | Ultrasonic Status |
|---|---|---:|---|---:|

The current firmware uploads every 5 seconds.

## 7. Important implementation notes

- The ultrasonic percentage is a calculated activity indicator based on the current sweep interval, not a measured acoustic output or insect count.
- When ultrasonic is OFF, the reported percentage is 0. Ensure the Apps Script validation accepts 0–100.
- The current firmware does not queue readings while Wi-Fi is offline; it skips those uploads.
- HTTPS certificate verification is disabled in this starter implementation (`setInsecure()`). Use certificate validation for production deployments.
- Apps Script Web App deployments may need redeployment after server-side code changes.
