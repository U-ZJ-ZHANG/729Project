#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <NimBLEDevice.h>

const char* ssid     = "2.4G"; 
const char* password = "WASD3.1415926"; 

const char* IFTTT_KEY   = "blQRbxPzlbKNssDhYfV2oM";  
const char* EVENT_NAME  = "OODA-O1"; 
const char* HOST_IFTTT  = "maker.ifttt.com";
const int   PORT_IFTTT  = 443;

#define PIN_PIR 25
#define PIN_LED 26

const char* TRUST_UUID = "b9407f30-f5f8-466e-aff9-25556b57fe6d";
bool trustedFound = false;

WiFiClientSecure iftttClient;

class MyAdvertisedDeviceCallbacks : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* dev) {
    if (dev->haveServiceUUID()) {
      std::string uuid = dev->getServiceUUID().toString();
      if (uuid == TRUST_UUID) {
        Serial.println("Trusted device detected!");
        trustedFound = true;
      }
    }
  }
};

void sendToIFTTT(String msg) {
  String url = "/trigger/" + String(EVENT_NAME) + "/with/key/" + IFTTT_KEY;
  String payload = String("{\"value1\":\"") + msg + "\"}";

  if (!iftttClient.connect(HOST_IFTTT, PORT_IFTTT)) {
    Serial.println("[IFTTT] Connection failed.");
    return;
  }

  iftttClient.println("POST " + url + " HTTP/1.1");
  iftttClient.println("Host: " + String(HOST_IFTTT));
  iftttClient.println("User-Agent: ESP32");
  iftttClient.println("Content-Type: application/json");
  iftttClient.print("Content-Length: ");
  iftttClient.println(payload.length());
  iftttClient.println();
  iftttClient.println(payload);

  Serial.println("[IFTTT] Event sent: " + msg);

  delay(500);
  iftttClient.stop();
}

bool scanForTrusted(uint32_t scanTimeSec = 3) {
  trustedFound = false;
  NimBLEScan* pScan = NimBLEDevice::getScan();
  pScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks(), false);
  pScan->setActiveScan(true);
  pScan->setInterval(45);
  pScan->setWindow(30);
  pScan->start(scanTimeSec, false);
  return trustedFound;
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // WiFi setup
  Serial.print("[WiFi] Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[WiFi] Connected!");
  iftttClient.setInsecure();  

  NimBLEDevice::init("AlarmScanner");
  NimBLEDevice::setPower(ESP_PWR_LVL_P7);
}

void loop() {
  if (digitalRead(PIN_PIR) == HIGH) {
    Serial.println("Motion detected! Scanning BLE...");

    bool found = scanForTrusted(3);

    if (found) {
      Serial.println("Allies nearby.");
      digitalWrite(PIN_LED, LOW);
      sendToIFTTT("Allies nearby ✅");
    } else {
      Serial.println("Intruder detected!");
      digitalWrite(PIN_LED, HIGH);
      sendToIFTTT("Motion detected ❌ - Untrusted");
      delay(5000);
      digitalWrite(PIN_LED, LOW);
    }
  }
  delay(500);
}
