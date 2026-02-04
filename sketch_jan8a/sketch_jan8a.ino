#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

#define DHTPIN 15
#define RED_LED_PIN 2  // GPIO 2 for red LED

#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

const char* ssid = ".";
const char* password = "12345678";

const char* serverURL = "http://10.141.197.37:5000/api/temperature";

const char* storageID = "COLD_STORAGE_02";
const char* rfidTag = "096F776C";  // The drug currently in this storage

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  pinMode(RED_LED_PIN, OUTPUT);
  digitalWrite(RED_LED_PIN, LOW);
  
  Serial.println("\n");
  Serial.println("Cold Storage Monitoring + LED");
  Serial.println("\n");
  
  dht.begin();
  // Serial.println("DHT11 initialized");
  // Serial.println("RED LED initialized on GPIO 2");
  
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi Connected!");
    Serial.print("   IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi Failed!");
  }
  
  Serial.println("\nStarting monitoring...\n");
}

void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  
  if (isnan(temp) || isnan(hum)) {
    Serial.println("Sensor read failed!");
    delay(2000);
    return;
  }
  
  Serial.println("-----");
  Serial.printf("Temp: %.1f°C\n", temp);
  Serial.printf("Humidity: %.1f%%\n", hum);
  
  bool shouldBlinkRed = sendToServer(temp, hum);
  
  if (shouldBlinkRed) {
    blinkRedLED();
  } else {
    digitalWrite(RED_LED_PIN, LOW);
  }
  
  delay(5000);
}

bool sendToServer(float temp, float hum) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected!");
    return false;
  }
  
  HTTPClient http;
  http.begin(serverURL);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(10000);
  
  StaticJsonDocument<256> doc;
  doc["temperature"] = temp;
  doc["humidity"] = hum;
  doc["storageID"] = storageID;
  doc["rfidTag"] = rfidTag; 
  doc["timestamp"] = millis() / 1000;
  
  String json;
  serializeJson(doc, json);
  
  Serial.print("Sending... ");
  
  int code = http.POST(json);
  
  bool blinkRed = false;
  
  if (code == 200) {
    Serial.println("Success!");
    
    String response = http.getString();
    
    StaticJsonDocument<512> responseDoc;
    deserializeJson(responseDoc, response);
    
    blinkRed = responseDoc["blinkRed"] | false;
    bool isViolation = responseDoc["isViolation"] | false;
    
    if (isViolation) {
      Serial.println("TEMPERATURE VIOLATION DETECTED!");
      Serial.println("RED LED WILL BLINK");
    }
    
  } else {
    Serial.printf("Error: %d\n", code);
  }
  
  http.end();
  return blinkRed;
}

void blinkRedLED() {
  for (int i = 0; i < 6; i++) {
    digitalWrite(RED_LED_PIN, HIGH);
    delay(200);
    digitalWrite(RED_LED_PIN, LOW);
    delay(200);
  }
}
