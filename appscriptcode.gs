
// =====================================================
// INSECT REPELLER - GOOGLE APPS SCRIPT BACKEND
// =====================================================

const CONFIG = {
  SPREADSHEET_ID: "************************************",
  DATA_SHEET: "*****************************",
  API_TOKEN: "***************************",
  DEVICE_ID: "********************************",
  MAX_DASHBOARD_RECORDS: 100,
  OFFLINE_TIMEOUT_MS: 35000
};

// =====================================================
// SHEET CONFIGURATION
// =====================================================

const HEADERS = [
  "Timestamp",          // A
  "Device ID",          // B
  "Servo",              // C
  "Ultrasonic",         // D
  "Ultrasonic Status"   // E
];


// =====================================================
// SPREADSHEET HELPERS
// =====================================================

function getSpreadsheet() {

  return SpreadsheetApp.openById(
    CONFIG.SPREADSHEET_ID
  );

}


function getDataSheet() {

  const ss = getSpreadsheet();

  let sheet = ss.getSheetByName(
    CONFIG.DATA_SHEET
  );

  if (!sheet) {

    sheet = ss.insertSheet(
      CONFIG.DATA_SHEET
    );

  }

  if (sheet.getLastRow() === 0) {

    sheet.getRange(
      1, 1, 1, HEADERS.length
    ).setValues([HEADERS]);

    sheet.setFrozenRows(1);

    sheet.getRange(
      1, 1, 1, HEADERS.length
    )
    .setFontWeight("bold")
    .setBackground("#173b35")
    .setFontColor("#ffffff");

    sheet.autoResizeColumns(
      1, HEADERS.length
    );

  }

  return sheet;

}


// =====================================================
// RESPONSE HELPERS
// =====================================================

function jsonResponse(data) {

  return ContentService
    .createTextOutput(
      JSON.stringify(data)
    )
    .setMimeType(
      ContentService.MimeType.JSON
    );

}


function validNumber(value) {

  return (
    value !== null &&
    value !== undefined &&
    value !== "" &&
    Number.isFinite(Number(value))
  );

}


function booleanValue(value) {

  if (value === true || value === 1) {
    return true;
  }

  if (typeof value === "string") {

    const normalized = value
      .trim()
      .toLowerCase();

    return (
      normalized === "true" ||
      normalized === "1" ||
      normalized === "on"
    );

  }

  return false;

}


function ultrasonicStatus(value) {

  return booleanValue(value) ? "ON" : "OFF";

}


// =====================================================
// ESP32 POST HANDLER
// Receives JSON data from ESP32
// =====================================================

function doPost(e) {

  const lock = LockService.getScriptLock();

  try {

    // 1. Validate request

    if (
      !e ||
      !e.postData ||
      !e.postData.contents
    ) {

      return jsonResponse({

        success: false,
        message: "Empty request"

      });

    }


    // 2. Parse JSON

    let data;

    try {

      data = JSON.parse(
        e.postData.contents
      );

    } catch (error) {

      return jsonResponse({

        success: false,
        message: "Invalid JSON"

      });

    }


    // 3. Authenticate device

    if (data.token !== CONFIG.API_TOKEN) {

      return jsonResponse({

        success: false,
        message: "Invalid API token"

      });

    }


    // 4. Validate servo

    if (
      !validNumber(data.servo) ||
      Number(data.servo) < 0 ||
      Number(data.servo) > 180
    ) {

      return jsonResponse({

        success: false,
        message: "Invalid servo position"

      });

    }


    // 5. Validate ultrasonic status percentage

if (
  !validNumber(data.ultrasonic_status) ||
  Number(data.ultrasonic_status) < 0 ||
  Number(data.ultrasonic_status) > 100
) {
  return jsonResponse({
    success: false,
    message: "Invalid ultrasonic status"
  });


    }


    // 6. Validate ultrasonic switch

    if (
      data.ultrasonic === undefined ||
      data.ultrasonic === null
    ) {

      return jsonResponse({

        success: false,
        message: "Missing ultrasonic status"

      });

    }


    // 7. Acquire lock

    if (!lock.tryLock(10000)) {

      return jsonResponse({

        success: false,
        message: "Server busy. Retry later."

      });

    }


    // 8. Prepare spreadsheet

    const sheet = getDataSheet();

    const timestamp = new Date();


    // 9. Convert values

    const deviceID = String(
      data.device_id || CONFIG.DEVICE_ID
    );

    const servo = Number(data.servo);

    const ultrasonic = ultrasonicStatus(
      data.ultrasonic
    );

    const status = Number(
      data.ultrasonic_status
    );


    // 10. Prepare row

    const row = [

      timestamp,
      deviceID,
      servo,
      ultrasonic,
      status

    ];


    // 11. Insert newest reading at row 2

    sheet.insertRowBefore(2);

    sheet.getRange(
      2, 1, 1, HEADERS.length
    ).setValues([row]);

    sheet.getRange(2, 1)
      .setNumberFormat(
        "yyyy-mm-dd hh:mm:ss"
      );

    SpreadsheetApp.flush();


    // 12. Success response

    return jsonResponse({

      success: true,

      message: "Insect repeller data saved",

      device_id: deviceID,

      servo: servo,

      ultrasonic: ultrasonic,

      ultrasonic_status: status,

      timestamp: timestamp.getTime()

    });


  } catch (error) {

    return jsonResponse({

      success: false,

      message: String(error)

    });

  } finally {

    if (lock.hasLock()) {
      lock.releaseLock();
    }

  }

}


// =====================================================
// DASHBOARD DATA API
// =====================================================

function getDashboardData() {

  try {

    const sheet = getDataSheet();

    const lastRow = sheet.getLastRow();

    if (lastRow < 2) {

      return {

        success: true,
        online: false,
        records: []

      };

    }


    // Read latest records

    const count = Math.min(

      lastRow - 1,

      CONFIG.MAX_DASHBOARD_RECORDS

    );


    const values = sheet
      .getRange(
        2, 1, count, HEADERS.length
      )
      .getValues();


    // Convert spreadsheet data to JSON

    const records = values.map(function(row) {

      const timestamp = row[0] instanceof Date
        ? row[0].getTime()
        : new Date(row[0]).getTime();

      return {

        timestamp: timestamp,

        device_id: row[1],

        servo: Number(row[2]),

        ultrasonic: row[3],

        ultrasonic_status: Number(row[4])

      };

    });


    // Check device online status

    const latest = records[0];

    const age = Date.now() - latest.timestamp;

    const online =

      Number.isFinite(latest.timestamp) &&
      age >= 0 &&
      age <= CONFIG.OFFLINE_TIMEOUT_MS;


    return {

      success: true,

      online: Boolean(online),

      records: records,

      serverTime: Date.now(),

      latestDevice: latest.device_id

    };


  } catch (error) {

    return {

      success: false,

      message: String(error),

      records: []

    };

  }

}


// =====================================================
// GET REQUEST
// HEALTH CHECK + DASHBOARD API
// =====================================================

function doGet(e) {

  // Dashboard request
  if (
    e &&
    e.parameter &&
    e.parameter.action === "dashboard"
  ) {

    return jsonResponse(
      getDashboardData()
    );

  }


  // API health check

  return jsonResponse({

    success: true,

    device: "INSECT-01",

    service: "INSECT REPELLER API",

    status: "READY",

    message: "Google Apps Script endpoint is working",

    expectedFields: [

      "token",
      "device_id",
      "servo",
      "ultrasonic",
      "ultrasonic_status"

    ]

  });

}
