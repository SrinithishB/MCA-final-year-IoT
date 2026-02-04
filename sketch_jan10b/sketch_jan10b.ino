#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10
#define RST_PIN 9
#define RED_LED_PIN 8

MFRC522 rfid(SS_PIN, RST_PIN);

const char* readerID = "READER_02";

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  pinMode(RED_LED_PIN, OUTPUT);
  digitalWrite(RED_LED_PIN, LOW);
}

void loop() {

  // Listen for server command
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command == "BLINK_RED") {
      blinkRedLED();
    }
  }

  // Check for RFID card
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  String tagID = readTagID();
  unsigned long timestamp = millis() / 1000;

  // Send scan as JSON
  Serial.print("{");
  Serial.print("\"tagID\":\""); Serial.print(tagID); Serial.print("\",");
  Serial.print("\"readerID\":\""); Serial.print(readerID); Serial.print("\",");
  Serial.print("\"timestamp\":"); Serial.print(timestamp);
  Serial.println("}");

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(2000);
}

String readTagID() {
  String tagID = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) tagID += "0";
    tagID += String(rfid.uid.uidByte[i], HEX);
  }

  tagID.toUpperCase();
  return tagID;
}

void blinkRedLED() {
  for (int i = 0; i < 6; i++) {
    digitalWrite(RED_LED_PIN, HIGH);
    delay(250);
    digitalWrite(RED_LED_PIN, LOW);
    delay(250);
  }
}
