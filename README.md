# INSECT REPELLER 









## Project files

```text
INSECT\\\\\\\_REPELLER/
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
PUBLISHED CANVAS: https://docs.google.com/spreadsheets/d/e/2PACX-1vRDffVmYs-tkqtsjgF\_TtSNcnnbNwlpGApdm9YJ2TDu8p49Dqp\_dzagPCarxCJWiiD1HpR-blS7d1sH/pubhtml?gid=791739164\&single=true

## 1\. Credentials

1. Open `incectseceret.h`.
2. Replace `YOUR\\\\\\\_SSID` and `YOUR\\\\\\\_WIFI\\\\\\\_PASSWORD` with your Wi-Fi credentials.
3. Replace `YOUR\\\\\\\_BLYNK\\\\\\\_DEVICE\\\\\\\_AUTH\\\\\\\_TOKEN` with the Auth Token from your Blynk device.
4. The supplied Google Apps Script URL and API token are already entered.

Keep `incectseceret.example.h` use it for your own credentials.

## 2\. Blynk setup

Template:

* Template ID: `\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*`
* Template name: `\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*\\\\\\\*`

Create these datastreams exactly:

|Virtual pin|Name|Type|Min|Max|
|-|-|-|-:|-:|
|V0|Servo|Integer|0|180|
|V1|Status ultrasonic|Integer|0|100|
|V2|UltraSwitch|Integer|0|1|

Suggested widgets:

* V0: Slider (0–180)
* V1: Gauge or labelled value (0–100)
* V2: Switch (0/1)

V0 controls the servo target angle. V1 reports the calculated activity percentage. V2 enables/disables ultrasonic TRIG bursts.

## 3\. Wiring

Default pins:

|Module|ESP8266 pin|
|-|-|
|Servo signal|D6|
|Ultrasonic TRIG input|D5|
|Servo GND|GND|
|Ultrasonic GND|GND|

The servo must use a suitable external regulated supply. Join the external supply ground to ESP8266 GND. Do not power a high-current servo from the ESP8266 3.3V pin.

The firmware uses TRIG only, with no ECHO or distance measurement.

\*\*Important:\*\*Do not connect a raw high-power transducer directly to an ESP8266 GPIO.

## 4\. Adjustable timing

Edit `incectconfig.h`:

```cpp
#define SERVO\\\\\\\_STEP\\\\\\\_SIZE             1
#define SERVO\\\\\\\_STEP\\\\\\\_DELAY\\\\\\\_MS         15

#define ULTRASONIC\\\\\\\_MIN\\\\\\\_INTERVAL\\\\\\\_MS  70
#define ULTRASONIC\\\\\\\_MAX\\\\\\\_INTERVAL\\\\\\\_MS  500
#define ULTRASONIC\\\\\\\_INTERVAL\\\\\\\_STEP\\\\\\\_MS 10
```

Servo:

* Increase `SERVO\\\\\\\_STEP\\\\\\\_DELAY\\\\\\\_MS` for slower movement.
* Decrease it for faster movement.
* Keep `SERVO\\\\\\\_STEP\\\\\\\_SIZE` at 1 for fine movement.

Ultrasonic:

* Interval sweeps 70 → 80 → ... → 500 → ... → 70 ms.
* `ULTRASONIC\\\\\\\_HIGH\\\\\\\_US` controls the TRIG HIGH pulse width.

## 5\. Arduino IDE setup

1. Install ESP8266 board support.
2. Select **NodeMCU 1.0 (ESP-12E Module)** or your matching ESP8266 board.
3. Install libraries:

   * Blynk
   * ESP8266 board package (includes ESP8266WiFi, ESP8266HTTPClient and BearSSL)
   * Servo library compatible with ESP8266
4. Keep all project files in one folder named `INSECT\\\\\\\_REPELLER`.
5. Open `incectreppler.ino`.
6. Select the correct COM port and upload.

## 6\. Google Sheets fields

The Apps Script expects this JSON:

```json
{
  "token": "YOUR\\\\\\\_API\\\\\\\_TOKEN",
  "device\\\\\\\_id": "INSECT-01",
  "servo": 90,
  "ultrasonic": true,
  "ultrasonic\\\\\\\_status": 85
}
```

The `INSECT\\\\\\\_DATA` tab should have:

|Timestamp|Device ID|Servo|Ultrasonic|Ultrasonic Status|
|-|-|-:|-|-:|

The current firmware uploads every 5 seconds.

## 7\. Important implementation notes

* The ultrasonic percentage is a calculated activity indicator based on the current sweep interval, not a measured acoustic output or insect count.
* When ultrasonic is OFF, the reported percentage is 0. Ensure the Apps Script validation accepts 0–100.
* The current firmware does not queue readings while Wi-Fi is offline; it skips those uploads.
* HTTPS certificate verification is disabled in this starter implementation (`setInsecure()`). Use certificate validation for production deployments.
* Apps Script Web App deployments may need redeployment after server-side code changes.

