#include <WiFi.h>
#include <AsyncMqttClient.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ElegantOTA.h>

// SoftAP MODE setup
char APssid[32] = "Caller";
char APpassword[16] = "12345678";
IPAddress ap_ip(192, 168, 4, 2);
IPAddress ap_gateway(192, 168, 4, 1);
IPAddress ap_subnet(255, 255, 255,0);

// OTA progress
unsigned long ota_progress_millis = 0;

void onOTAStart();
void onOTAProgress(size_t current, size_t final);
void onOTAEnd(bool success);

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

void setup() {
  Serial.begin(115200);
  Serial.println();
// Run ESP32 in AP mode
  WiFi.mode(WIFI_MODE_AP); // AP only
  WiFi.softAPConfig(ap_ip, ap_gateway, ap_subnet);
  String mac_add = WiFi.softAPmacAddress();
  mac_add.replace(":", "");
  strcat(APssid, mac_add.c_str());
  
  WiFi.softAP(APssid, APpassword);
  Serial.print("AP SSID: ");
  Serial.println(APssid);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
  
  // Setting OTA
  ElegantOTA.begin(&server);
  ElegantOTA.setAuth("admin", "admin");
  // ElegantOTA callbacks
  ElegantOTA.onStart(onOTAStart);
  ElegantOTA.onProgress(onOTAProgress);
  ElegantOTA.onEnd(onOTAEnd);

  server.begin();
}

void loop() {

    ElegantOTA.loop();
    
}


void onOTAStart() {
  // Log when OTA has started
  Serial.println("OTA update started!");
}

void onOTAProgress(size_t current, size_t final) {
  // Log every 1 second
  if (millis() - ota_progress_millis > 1000) {
    ota_progress_millis = millis();
    Serial.printf("OTA Progress Current: %u bytes, Final: %u bytes\n", current, final);
  }
}

void onOTAEnd(bool success) {
  // Log when OTA has finished
  if (success) {
    Serial.println("OTA update finished successfully!");
  } else {
    Serial.println("There was an error during OTA update!");
  }
}
