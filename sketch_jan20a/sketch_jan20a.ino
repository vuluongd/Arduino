#include <WiFi.h>

const char* ssid = "Redmi Note 10 5G"; 
const char* password = "vluong25";

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("\nConnecting to WiFi Network ..");
  while(WiFi.status() != WL_CONNECTED){
    Serial.print(".");
    delay(100);
    }
  Serial.println("\nConnected to the Wifi network");
  Serial.print("local ESP32 IP: ");
  Serial.println(WiFi.localIP()); 

}

void loop() {
}
