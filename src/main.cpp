#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define bleServerName "HeartstoneBLE"
#define SERVICE_UUID        "91bad492-b950-4226-aa2b-4ede9fa42f59"
#define CHARACTERISTIC_UUID "ca73b3ba-39f6-4ab3-91ae-186dc9577d99"

BLECharacteristic* pCharacteristic;
BLEDescriptor* characteristicDescriptor = new BLEDescriptor(BLEUUID((uint16_t)0x2902));
bool deviceConnected = false;
bool wifiConnected = false;

void sendBLEJson(DynamicJsonDocument& doc) {
  String msg;
  serializeJson(doc, msg);\
  Serial.println("**JSON sent:");
  Serial.println(msg);
  pCharacteristic->setValue(msg.c_str());
  pCharacteristic->notify();
  delay(150);
}

void handleGetNetworks(const String& teamId) {
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; ++i) {
    auto* response = new DynamicJsonDocument(512);
    (*response)["ssid"] = WiFi.SSID(i);
    (*response)["strength"] = WiFi.RSSI(i);
    (*response)["encryption"] = WiFi.encryptionType(i);
    (*response)["teamId"] = teamId;
    sendBLEJson(*response);
    delete response;
  }
}

void handleConnectWiFi(const String& ssid, const String& password) {
  WiFi.begin(ssid.c_str(), password.c_str());
  Serial.print("**Connecting to WiFi: ");
  Serial.println(ssid);
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }
  Serial.println();

  wifiConnected = (WiFi.status() == WL_CONNECTED);
  auto* response = new DynamicJsonDocument(256);
  (*response)["ssid"] = ssid;
  (*response)["connected"] = wifiConnected;
  (*response)["teamId"] = "A43";
  sendBLEJson(*response);
  delete response;
}

void handleGetData() {
  if (!wifiConnected) {
    Serial.println("WiFi not connected. Cannot fetch data.");
    return;
  }

  HTTPClient http;
  http.begin("http://proiectia.bogdanflorea.ro/api/hearthstone/cards");
  int code = http.GET();
  if (code > 0) {
    String body = http.getString();
    auto* json = new DynamicJsonDocument(16384);
    DeserializationError err = deserializeJson(*json, body);
    if (!err) {
      JsonArray list = (*json).as<JsonArray>();
      for (JsonObject item : list) {
        auto* response = new DynamicJsonDocument(16384);
        (*response)["id"] = item["cardId"];
        (*response)["name"] = item["name"];
        (*response)["image"] = item["thumbnailUrl"] | "";
        (*response)["teamId"] = "A43";
        sendBLEJson(*response);
        delete response;
      }
    } else {
      Serial.println("JSON parsing error");
    }
    delete json;
  }
  http.end();
}

void handleGetDetails(const String& cardId) {
  if (!wifiConnected) {
    Serial.println("WiFi not connected. Cannot fetch details.");
    return;
  }

  HTTPClient http;
  http.begin("http://proiectia.bogdanflorea.ro/api/hearthstone/card?cardId=" + cardId);
  int code = http.GET();
  if (code > 0) {
    String body = http.getString();
    auto* json = new DynamicJsonDocument(16384);
    DeserializationError err = deserializeJson(*json, body);
    if (!err) {
      Serial.print("Card ID: ");
      Serial.println(cardId);

      String* desc = new String();
      *desc += "Card Set: " + String((*json)["cardSet"] | "") + "\n";
      *desc += "Type: " + String((*json)["type"] | "") + "\n";
      *desc += "Rarity: " + String((*json)["rarity"] | "N/A") + "\n";
      *desc += "Cost: " + String((*json)["cost"] | 0) + "\n";
      *desc += "Attack: " + String((*json)["attack"] | 0) + "\n";
      *desc += "Health: " + String((*json)["health"] | 0) + "\n";
      *desc += "Text: " + String((*json)["text"] | "") + "\n";
      *desc += "Flavor: " + String((*json)["flavor"] | "N/A") + "\n";
      *desc += "Collectible: " + String(((*json)["collectible"] | false) ? "yes" : "no") + "\n";
      *desc += "Player Class: " + String((*json)["playerClass"] | "") + "\n";
      *desc += "Locale: " + String((*json)["locale"] | "") + "\n";

      if ((*json)["mechanics"].is<JsonArray>()) {
        JsonArray mechanics = (*json)["mechanics"].as<JsonArray>();
        *desc += "Mechanics: ";
        for (JsonObject mech : mechanics) {
          *desc += (String(mech["name"].as<const char*>()) + ", ");
        }
        desc->trim();
        //*desc += "\n";
      }

      auto* response = new DynamicJsonDocument(16384);
      (*response)["action"] = "getDetails";
      (*response)["cardId"] = cardId;
      (*response)["id"] = (*json)["cardId"] | "";
      (*response)["name"] = (*json)["name"] | "";
      (*response)["image"] = (*json)["thumbnailUrl"] | "";
      (*response)["description"] = *desc;
      (*response)["teamId"] = "A43";
      sendBLEJson(*response);
      delete response;
      delete desc;
    } else {
      Serial.println("JSON parsing error");
    }
    delete json;
  }
  http.end();
}

class CharCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    std::string input = characteristic->getValue();
    String message = String(input.c_str());
    Serial.print("Received: ");
    Serial.println(message);

    auto* doc = new DynamicJsonDocument(1024);
    DeserializationError err = deserializeJson(*doc, message);
    if (err) {
      Serial.println("JSON error");
      delete doc;
      return;
    }

    String action = (*doc)["action"] | "";
    if (action == "getNetworks") {
      handleGetNetworks((*doc)["teamId"] | "UNKNOWN");
    } else if (action == "connect") {
      handleConnectWiFi((*doc)["ssid"] | "", (*doc)["password"] | "");
    } else if (action == "getData") {
      handleGetData();
    } else if (action == "getDetails") {
      handleGetDetails((*doc)["id"].as<String>());
    } else {
      Serial.println("Unknown command");
    }
    delete doc;
  }
};

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    deviceConnected = true;
    Serial.println("---BLE Connected---");
  }
  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;
    wifiConnected = false;
    Serial.println("---BLE Disconnected---");
  }
};

void setup() {
  Serial.begin(115200);
  BLEDevice::init(bleServerName);
  BLEServer* pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService* pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  pCharacteristic->addDescriptor(characteristicDescriptor);
  pCharacteristic->setCallbacks(new CharCallbacks());

  pService->start();
  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->start();

  Serial.println("----Device online----");
}

void loop() {

}
