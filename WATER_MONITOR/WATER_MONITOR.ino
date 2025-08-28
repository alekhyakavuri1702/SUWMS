#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Wi-Fi credentials
#define WIFI_SSID "Paadu_Gajala"
#define WIFI_PASSWORD "12345678"

// Firebase credentials
#define API_KEY "AIzaSyAMHEnJOoeymPaVMEuLM_ywLc7uuAm-uSM"
#define DATABASE_URL "https://smartwatersystem-74f77-default-rtdb.asia-southeast1.firebasedatabase.app/"

// Sensor pins
#define PH_PIN 35
#define TDS_PIN 34
#define TEMP_PIN 18
#define TURBIDITY_PIN 33

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
bool signupOK = false;

// OneWire and DS18B20
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
#define DEVICE_DISCONNECTED_C -127

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  sensors.begin();  // Start DS18B20

  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n\u2705 Wi-Fi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Firebase configuration
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Anonymous sign-in
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("\u2705 Firebase sign-up successful");
    signupOK = true;
  } else {
    Serial.printf("\u274C Firebase sign-up failed: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  if (Firebase.ready() && signupOK && millis() - sendDataPrevMillis > 5000) {
    sendDataPrevMillis = millis();

    // Read pH
    int phRaw = analogRead(PH_PIN);
    float phVoltage = (phRaw / 4095.0) * 3.3;
    float pH = 7.5 + ((1.57 - phVoltage) / 0.18);

    // Read TDS
    int tdsRaw = analogRead(TDS_PIN);
    float tdsVoltage = (tdsRaw / 4095.0) * 3.3;
    float tdsValue = (133.42 * pow(tdsVoltage, 3) - 255.86 * pow(tdsVoltage, 2) + 857.39 * tdsVoltage) * 0.5;

    // Read Temperature
    sensors.requestTemperatures();
    float temperature = sensors.getTempCByIndex(0);

    // Read Turbidity (JD232)
    int turbidityRaw = analogRead(TURBIDITY_PIN);
    float turbidityVoltage = (turbidityRaw / 4095.0) * 3.3;
    float turbidityNTU = ((turbidityVoltage - 2.5) * -112.0 + 100.0)/10.0;

    // Send to Firebase
    if (Firebase.RTDB.setFloat(&fbdo, "/sensorData/pH", pH)) {
      Serial.printf("\u2705 pH sent: %.2f\n", pH);
    } else {
      Serial.print("\u274C pH Error: "); Serial.println(fbdo.errorReason());
    }

    if (Firebase.RTDB.setFloat(&fbdo, "/sensorData/TDS", tdsValue)) {
      Serial.printf("\u2705 TDS sent: %.2f ppm\n", tdsValue);
    } else {
      Serial.print("\u274C TDS Error: "); Serial.println(fbdo.errorReason());
    }

    if (temperature != DEVICE_DISCONNECTED_C) {
      if (Firebase.RTDB.setFloat(&fbdo, "/sensorData/Temperature", temperature)) {
        Serial.printf("\u2705 Temp sent: %.2f Â°C\n", temperature);
      } else {
        Serial.print("\u274C Temp Error: "); Serial.println(fbdo.errorReason());
      }
    } else {
      Serial.println("\u274C DS18B20 not detected! Check wiring.");
    }

    if (Firebase.RTDB.setFloat(&fbdo, "/sensorData/Turbidity", turbidityNTU)) {
      Serial.printf("\u2705 Turbidity sent: %.2f NTU\n", turbidityNTU);
    } else {
      Serial.print("\u274C Turbidity Error: "); Serial.println(fbdo.errorReason());
    }
  }
}