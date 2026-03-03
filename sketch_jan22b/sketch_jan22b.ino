#include <WiFi.h>

#define MQTT_MAX_PACKET_SIZE 256
#include <PubSubClient.h>

#include <ArduinoJson.h>

// ===== ASYNC OTA =====
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ElegantOTA.h>
// =====================

#define BTN1 26
#define BTN2 27
#define LED1 16
#define LED2 13

const char* ssid = "vluong";
const char* pass = "vluong25";

const char* broker = "10.227.119.203";
const int   port   = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// ===== Async WebServer for OTA =====
AsyncWebServer server(80);
// ==================================

int btn1State = LOW;
int btn2State = LOW;

String baseTopic;

String tStatus()     { return baseTopic + "/status"; }
String tConn()       { return baseTopic + "/status/connection"; }
String tOn()         { return baseTopic + "/control/on"; }
String tOff()        { return baseTopic + "/control/off"; }
String tBuffer()     { return baseTopic + "/control/buffer"; }

// ================= MQTT STATUS =================
void publishStatus() {
  StaticJsonDocument<128> doc;
  JsonArray arr = doc.to<JsonArray>();

  JsonArray a1 = arr.createNestedArray();
  a1.add(1);
  a1.add(digitalRead(BTN1) == LOW ? 1 : 2);

  JsonArray a2 = arr.createNestedArray();
  a2.add(2);
  a2.add(digitalRead(BTN2) == LOW ? 1 : 2);

  JsonArray a3 = arr.createNestedArray();
  a3.add(3);
  a3.add(digitalRead(LED1) == HIGH ? 1 : 2);

  JsonArray a4 = arr.createNestedArray();
  a4.add(4);
  a4.add(digitalRead(LED2) == HIGH ? 1 : 2);

  char buf[128];
  serializeJson(doc, buf);

  client.publish(tStatus().c_str(), buf, false);

  Serial.print("STATUS -> ");
  Serial.println(buf);
}

// ================= MQTT CALLBACK =================
void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, payload, length)) return;

  String t = topic;

  if (t.endsWith("/control/on")) {
    for (int p : doc["controlOn"].as<JsonArray>()) {
      if (p == 3) digitalWrite(LED1, HIGH);
      if (p == 4) digitalWrite(LED2, HIGH);
    }
    publishStatus();
  }

  else if (t.endsWith("/control/off")) {
    for (int p : doc["controlOff"].as<JsonArray>()) {
      if (p == 3) digitalWrite(LED1, LOW);
      if (p == 4) digitalWrite(LED2, LOW);
    }
    publishStatus();
  }

  else if (t.endsWith("/control/buffer")) {
    for (JsonArray item : doc.as<JsonArray>()) {
      int id = item[0];
      int status = item[1];

      if (id == 3) digitalWrite(LED1, status == 1 ? HIGH : LOW);
      else if (id == 4) digitalWrite(LED2, status == 1 ? HIGH : LOW);

      Serial.printf("BUFFER APPLY: id=%d status=%d\n", id, status);
    }
    publishStatus();
  }
}

// ================= MQTT RECONNECT =================
void reconnectMQTT() {
  while (!client.connected()) {
    String cid = "esp32-" + WiFi.macAddress();
    Serial.print("MQTT connect... ");

    if (client.connect(cid.c_str())) {
      Serial.println("OK");

      client.subscribe(tOn().c_str());
      client.subscribe(tOff().c_str());
      client.subscribe(tBuffer().c_str());

      client.publish(tConn().c_str(), "{\"connection\":1}", true);
      publishStatus();
    } else {
      Serial.print("FAIL rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);

  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);

  // -------- WiFi --------
  WiFi.begin(ssid, pass);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK");

  baseTopic = WiFi.localIP().toString();
  Serial.print("BASE TOPIC: ");
  Serial.println(baseTopic);

  // -------- MQTT --------
  client.setServer(broker, port);
  client.setCallback(callback);

  // -------- OTA (Async ElegantOTA) --------
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "ESP32 MQTT + OTA OK");
  });

  ElegantOTA.begin(&server);
  ElegantOTA.setAuth("admin", "admin");

  ElegantOTA.onStart([]() {
    Serial.println("OTA Start");
  });

  ElegantOTA.onEnd([](bool success) {
    Serial.println(success ? "OTA Success" : "OTA Failed");
  });

  server.begin();

  Serial.print("OTA URL: http://");
  Serial.print(WiFi.localIP());
  Serial.println("/update");
}

// ================= LOOP =================
void loop() {
  if (!client.connected()) reconnectMQTT();
  client.loop();

  int s1 = digitalRead(BTN1);
  int s2 = digitalRead(BTN2);

  if (s1 != btn1State || s2 != btn2State) {
    btn1State = s1;
    btn2State = s2;
    publishStatus();
    delay(50);
  }
}
