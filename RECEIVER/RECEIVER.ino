#include <HardwareSerial.h>

#define LORA_RX 16   // ESP32 RX2 (connect to RYLR998 TX)
#define LORA_TX 17   // ESP32 TX2 (connect to RYLR998 RX)

// Relay pin
#define RELAY_PIN 25  

HardwareSerial LoRaSerial(2);

void sendAT(String cmd) {
  LoRaSerial.print(cmd);
  LoRaSerial.print("\r\n");   
  delay(200);
  while (LoRaSerial.available()) {
    Serial.write(LoRaSerial.read());  
  }
}

void setup() {
  Serial.begin(115200);
  LoRaSerial.begin(115200, SERIAL_8N1, LORA_RX, LORA_TX);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Relay OFF at start (active LOW)

  Serial.println("=== LoRa RYLR998 Receiver (Node 2 with Relay) ===");

  sendAT("AT");
  sendAT("AT+ADDRESS=2");       // Receiver address
  sendAT("AT+NETWORKID=5");     // Must match sender
  sendAT("AT+BAND=865000000");  // Frequency
  sendAT("AT+MODE=0");          // Normal mode
}

void loop() {
  if (LoRaSerial.available()) {
    String data = LoRaSerial.readStringUntil('\n');
    Serial.println("Received: " + data);

    // Extract message from +RCV response
    int firstComma = data.indexOf(',');
    int secondComma = data.indexOf(',', firstComma + 1);
    int thirdComma = data.indexOf(',', secondComma + 1);

    if (firstComma > 0 && secondComma > 0 && thirdComma > 0) {
      String message = data.substring(secondComma + 1, thirdComma);

      message.trim();
      Serial.println("Message: " + message);

      if (message == "START") {
        digitalWrite(RELAY_PIN, LOW);   // Relay ON
        Serial.println("Relay ON ✅");
      } 
      else if (message == "STOP") {
        digitalWrite(RELAY_PIN, HIGH);  // Relay OFF
        Serial.println("Relay OFF ❌");
      }
    }
  }
}
