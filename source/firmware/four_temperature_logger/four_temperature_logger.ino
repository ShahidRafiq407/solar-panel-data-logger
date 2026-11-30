// Portfolio bench build: load commands are printed over serial.
// Physical load outputs remain inputs. Use an isolated low-voltage fixture.
// fixed code :
#include <DHT.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <RTClib.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>

static void recordLoadCommand(uint8_t pin, uint8_t request) {
  static bool seen[64] = {};
  static uint8_t previous[64] = {};
  if (pin >= 64 || (seen[pin] && previous[pin] == request)) return;
  seen[pin] = true;
  previous[pin] = request;
  Serial.print("Load request on GPIO ");
  Serial.print(pin);
  Serial.print(": ");
  Serial.println(request);
}



// ==========================================
//    PIN CONFIGURATION
// ==========================================
const int chipSelect = 10;
#define DHTPIN 2
#define DHTTYPE DHT11
#define ONE_WIRE_BUS 3
const int VOLT_PIN = A0; // Adc1
const int CURR_PIN = A1; // adc2
const int RELAY_PIN = 4; // Pump relay D4

// ==========================================
//    HARDWARE CALIBRATION
// ==========================================
const float vRatio = 6.0;
const float shuntRes = 0.40; // Two 0.2 ohm resistors in series
const float vRef = 5.0;
const int ADC_NOISE_THRESHOLD = 2;

const float voltCalib = 0.745;
const float currCalib = 0.84;

// ==========================================
//    OBJECTS
// ==========================================
RTC_DS3231 rtc;
DHT dht(DHTPIN, DHTTYPE);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature dsSensors(&oneWire);

bool rtcOk = false;
char currentFileName[16] = "";

void createFileWithHeader(const char *fileName) {
  if (!SD.exists(fileName)) {
    File dataFile = SD.open(fileName, FILE_WRITE);
    if (dataFile) {
      dataFile.println(
          F("DateTime,Pump,Panel_V,Load_A,Power_W,DHT_TempHum,DS_Temp1,"
            "DS_Temp2,DS_Temp3,DS_Temp4,ADC1_V,ADC2_V"));
      dataFile.close();
      Serial.print(F("[SD] New file created: "));
      Serial.println(fileName);
    }
  }
}

void setup() {
  Serial.begin(115200);

  Wire.begin();
  Wire.setWireTimeout(1000, true);

  Serial.println(F("\n[SYSTEM STARTING] V13.3 Clean Production Build"));
  Serial.println(F("[CALIBRATION] Volt: 0.760, Current: 1.00"));

  if (!SD.begin(chipSelect)) {
    Serial.println(F("SD Card FAIL"));
  } else {
    Serial.println(F("SD Card OK"));
  }

  rtcOk = rtc.begin();
  if (rtcOk) {
    Serial.println(F("RTC OK"));
    if (rtc.lostPower()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    // ========================================================
    // ⏰ AUTO RTC TIME SYNC INSTRUCTIONS:
    // Agar apnay PC ka time automatically RTC me daalna hai to:
    // 1. Niche wali `rtc.adjust(...)` line se `//` hatayein (Uncomment karein).
    // 2. Code upload karein (PC ka automatically fetched time hardware me copy
    // ho jaega).
    // 3. Jese hi upload hoje, TO FORAN  dobara is line ke shuru mein `//` laga
    // dein aur WAPAS UPLOAD karein. (Warna har baar board restart honay par
    // system apna time peeche le jayega).
    // ========================================================
    // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  } else {
    Serial.println(F("RTC FAIL"));
  }

  dht.begin();
  dsSensors.begin();
  pinMode(VOLT_PIN, INPUT);
  pinMode(CURR_PIN, INPUT);
  pinMode(RELAY_PIN, INPUT);
  recordLoadCommand(RELAY_PIN,
               HIGH); // default OFF (relay is Active-LOW: LOW=ON, HIGH=OFF)

  Serial.println(F("==========================================================="
                   "=========================================="));
  Serial.println(
      F("DATE/TIME            | PUMP | Volt  | Amp   | Watt  | Temp/RH  | "
        "DS1   | DS2   | DS3   | DS4   | ADC1_V | ADC2_V"));
  Serial.println(F("==========================================================="
                   "=========================================="));
}

void loop() {
  static unsigned long lastRun = 0;

  if (millis() - lastRun >= 2000 || lastRun == 0) {
    lastRun = millis();

    // === DATETIME ===
    char dtBuf[24] = "2024-01-01 00:00:00";
    char todayFileName[16] = "fallback.csv";

    if (rtcOk) {
      DateTime now = rtc.now();
      sprintf(dtBuf, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(),
              now.day(), now.hour(), now.minute(), now.second());
      sprintf(todayFileName, "%04d%02d%02d.csv", now.year(), now.month(),
              now.day());
    }

    if (strcmp(todayFileName, currentFileName) != 0) {
      strcpy(currentFileName, todayFileName);
      createFileWithHeader(currentFileName);
    }

    // === POWER MEASUREMENTS ===
    long vSum = 0, iSum = 0;

    analogRead(VOLT_PIN); // Dummy read for ADC multi-channel stability
    delay(2);
    for (int i = 0; i < 70; i++) {
      vSum += analogRead(VOLT_PIN);
      delay(1);
    }

    analogRead(CURR_PIN); // Dummy read for ADC multi-channel stability
    delay(2);
    for (int i = 0; i < 70; i++) {
      iSum += analogRead(CURR_PIN);
      delay(1);
    }

    float vAvg = vSum / 70.0;
    float iAvg = iSum / 70.0;
    float adc1_voltage = (vAvg * vRef) / 1023.0;
    float adc2_voltage = (iAvg * vRef) / 1023.0;

    if (vAvg <= ADC_NOISE_THRESHOLD)
      vAvg = 0;
    if (iAvg <= ADC_NOISE_THRESHOLD)
      iAvg = 0;

    float rawPanelVolts = (vAvg * vRef / 1023.0) * vRatio;
    float rawShuntDrop = (iAvg * vRef / 1023.0);
    float rawPanelAmps = rawShuntDrop / shuntRes;

    float panelVolts = rawPanelVolts * voltCalib;
    float panelAmps = rawPanelAmps * currCalib;
    float powerWatts = panelVolts * panelAmps;

    // === DHT SENSOR ===
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    bool dhtValid = (!isnan(t) && !isnan(h));

    // === DS18B20 SENSORS ===
    dsSensors.requestTemperatures();
    float ds1 = dsSensors.getTempCByIndex(0);
    float ds2 = dsSensors.getTempCByIndex(1);
    float ds3 = dsSensors.getTempCByIndex(2);
    float ds4 = dsSensors.getTempCByIndex(3);
    bool ds1Valid = (ds1 > -50 && ds1 <= 125);
    bool ds2Valid = (ds2 > -50 && ds2 <= 125);
    bool ds3Valid = (ds3 > -50 && ds3 <= 125);
    bool ds4Valid = (ds4 > -50 && ds4 <= 125);

    // === PUMP RELAY LOGIC: Time-Based (RTC) ===
    // Active-LOW relay: LOW = Pump ON, HIGH = Pump OFF
    // Time set karne ke liye: startMins aur stopMins update karein
    bool isPumpOn = false;

    if (rtcOk) {
      int currentMins = rtc.now().hour() * 60 + rtc.now().minute();
      int startMins = 17 * 60 + 17; // 5:17 PM  <-- yahan ON time set karein
      int stopMins = 17 * 60 + 20;  // 5:20 PM  <-- yahan OFF time set karein

      if (currentMins >= startMins && currentMins < stopMins) {
        recordLoadCommand(RELAY_PIN, LOW); // Pump ON  (Active-LOW)
        isPumpOn = true;
      } else {
        recordLoadCommand(RELAY_PIN, HIGH); // Pump OFF (Active-LOW)
        isPumpOn = false;
      }
    }

    // === SERIAL OUTPUT ===
    Serial.print(dtBuf);
    Serial.print(F(" | "));
    if (isPumpOn)
      Serial.print(F("ON   | "));
    else
      Serial.print(F("OFF  | "));
    Serial.print(panelVolts, 2);
    Serial.print(F(" | "));
    Serial.print(panelAmps, 3);
    Serial.print(F(" | "));
    Serial.print(powerWatts, 2);
    Serial.print(F(" | "));

    if (dhtValid) {
      Serial.print(t, 1);
      Serial.print(F("/"));
      Serial.print(h, 0);
    } else {
      Serial.print(F("ERR"));
    }
    Serial.print(F(" | "));

    if (ds1Valid) {
      Serial.print(ds1, 1);
    } else {
      Serial.print(F("ERR"));
    }
    Serial.print(F(" | "));

    if (ds2Valid) {
      Serial.print(ds2, 1);
    } else {
      Serial.print(F("ERR"));
    }
    Serial.print(F(" | "));

    if (ds3Valid) {
      Serial.print(ds3, 1);
    } else {
      Serial.print(F("ERR"));
    }
    Serial.print(F(" | "));

    if (ds4Valid) {
      Serial.print(ds4, 1);
    } else {
      Serial.print(F("ERR"));
    }
    Serial.print(F(" | "));

    Serial.print((int)vAvg);
    Serial.print(F(" | "));
    Serial.println((int)iAvg);

    // === SD CARD LOGGING ===
    File dataFile = SD.open(currentFileName, FILE_WRITE);
    if (dataFile) {
      dataFile.print(dtBuf);
      dataFile.print(F(","));
      if (isPumpOn)
        dataFile.print(F("ON"));
      else
        dataFile.print(F("OFF"));
      dataFile.print(F(","));
      dataFile.print(panelVolts, 2);
      dataFile.print(F(","));
      dataFile.print(panelAmps, 3);
      dataFile.print(F(","));
      dataFile.print(powerWatts, 2);
      dataFile.print(F(","));

      if (dhtValid) {
        dataFile.print(t, 1);
        dataFile.print(F("/"));
        dataFile.print(h, 0);
      } else {
        dataFile.print(F("ERR"));
      }
      dataFile.print(F(","));

      if (ds1Valid) {
        dataFile.print(ds1, 1);
      } else {
        dataFile.print(F("ERR"));
      }
      dataFile.print(F(","));

      if (ds2Valid) {
        dataFile.print(ds2, 1);
      } else {
        dataFile.print(F("ERR"));
      }
      dataFile.print(F(","));

      if (ds3Valid) {
        dataFile.print(ds3, 1);
      } else {
        dataFile.print(F("ERR"));
      }
      dataFile.print(F(","));

      if (ds4Valid) {
        dataFile.print(ds4, 1);
      } else {
        dataFile.print(F("ERR"));
      }
      dataFile.print(F(","));

      dataFile.print((int)vAvg);
      dataFile.print(F(","));
      dataFile.println((int)iAvg);
      dataFile.close();
    }
  }
}