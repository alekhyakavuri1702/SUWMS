#include <HardwareSerial.h>

// ==== LoRa UART (RYLR998) ====
#define LORA_RX 16   // ESP32 RX2 (connect to RYLR998 TX)
#define LORA_TX 17   // ESP32 TX2 (connect to RYLR998 RX)
HardwareSerial LoRaSerial(2);

// ==== Ultrasonic Sensor (JSN-SR04M) ====
#define TRIG_PIN 5   // ESP32 GPIO5 -> TRIG
#define ECHO_PIN 18  // ESP32 GPIO18 -> ECHO

// Tank parameters
const float SENSOR_HEIGHT = 45.0;  // cm (sensor mounted above tank bottom)
const float TANK_DEPTH   = 20.0;   // cm (usable water depth of tank)

// Flags to avoid repeated messages
bool motorOn = false;
bool motorOff = false;

// Function to send AT commands
void sendAT(String cmd) {
  LoRaSerial.print(cmd);
  LoRaSerial.print("\r\n");   
  delay(100);
  while (LoRaSerial.available()) {
    Serial.write(LoRaSerial.read());
  }
}

// Measure distance (in cm)
long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  long distance = duration * 0.034 / 2;  // cm
  return distance;
}

void setup() {
  Serial.begin(115200);
  LoRaSerial.begin(115200, SERIAL_8N1, LORA_RX, LORA_TX); // ✅ RYLR998 default = 9600

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.println("=== LoRa RYLR998 Water Level Sender (ESP32 Node 1) ===");

  // LoRa Module setup
  sendAT("AT");
  sendAT("AT+ADDRESS=1");             // Sender address
  sendAT("AT+NETWORKID=5");           // Same network
  sendAT("AT+BAND=865000000");        // India frequency
  sendAT("AT+MODE=0");                // Normal mode
}

void loop() {
  long distance = getDistance();  
  float waterHeight = SENSOR_HEIGHT - distance;   // Water height from bottom
  if (waterHeight < 0) waterHeight = 0;           // Clamp to 0
  if (waterHeight > TANK_DEPTH) waterHeight = TANK_DEPTH; // Clamp to max

  float percent = (waterHeight / TANK_DEPTH) * 100.0;

  Serial.print("Distance: "); Serial.print(distance);
  Serial.print(" cm | Water Height: "); Serial.print(waterHeight);
  Serial.print(" cm | Tank Level: "); Serial.print(percent);
  Serial.println(" %");

  String message;

  // Tank below 20% → START motor
  if (percent < 20 && !motorOn) {
    message = "START";
    String cmd = "AT+SEND=2," + String(message.length()) + "," + message;
    sendAT(cmd);
    Serial.println("📡 Sent: " + message);
    motorOn = true;
    motorOff = false;
  }

  // Tank above 90% → STOP motor
  else if (percent > 90 && !motorOff) {
    message = "STOP";
    String cmd = "AT+SEND=2," + String(message.length()) + "," + message;
    sendAT(cmd);
    Serial.println("📡 Sent: " + message);
    motorOff = true;
    motorOn = false;
  }

  delay(5000); // check every 5 sec
}