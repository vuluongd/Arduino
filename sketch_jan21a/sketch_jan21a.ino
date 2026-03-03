#include <WiFi.h>
#include <PubSubClient.h>

#define PIN_BTN1 26
#define PIN_BTN2 27
#define PIN_LED1 16
#define PIN_LED2 13

int btn1State = 1;
int btn2State = 1;

const char* WIFI_SSID = "Redmi Note 10 5G";
const char* WIFI_PASS = "vluong25";

const char* MQTT_BROKER = "192.168.1.100";  
const int   MQTT_PORT  = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

void callback(char* topic, byte* payload, unsigned int length) {
  payload[length] = '\0';
  String msg = String((char*)payload);
  String tpc = String(topic);

  Serial.print("MQTT IN: ");
  Serial.print(tpc);
  Serial.print(" -> ");
  Serial.println(msg);

  if (tpc == "caller/01/gpio/output/1/set") {
    digitalWrite(PIN_LED1, (msg == "1") ? HIGH : LOW);
  }

  if (tpc == "caller/01/gpio/output/2/set") {
    digitalWrite(PIN_LED2, (msg == "1") ? HIGH : LOW);
  }
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Connecting MQTT...");
    if (client.connect("caller-01")) {
      Serial.println("OK");
      client.subscribe("caller/01/gpio/output/1/set");
      client.subscribe("caller/01/gpio/output/2/set");
    } else {
      Serial.println("FAILED, retry...");
      delay(2000);
    }
  }
}
void setup() {
  Serial.begin(115200);

  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);

  digitalWrite(PIN_LED1, LOW);
  digitalWrite(PIN_LED2, LOW);

  /* WIFI CONNECT */
  Serial.print("Connecting WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  /* MQTT SETUP */
  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(callback);
}
void loop() {
  if (!client.connected()) reconnectMQTT();
  client.loop();

  // BUTTON 1
  if (btn1State != digitalRead(PIN_BTN1)) {
    delay(50);
    int state = digitalRead(PIN_BTN1);
    if (state != btn1State) {
      btn1State = state;
      if (state == LOW) {
        Serial.println("nut nhan 1 duoc nhan");
        digitalWrite(PIN_LED1, HIGH);
        client.publish("caller/01/gpio/input/1", "1");
      } else {
        Serial.println("nut nhan 1 duoc khong duoc nhan");
        digitalWrite(PIN_LED1, LOW);
        client.publish("caller/01/gpio/input/1", "0");
      }
    }
  }

 
  if (btn2State != digitalRead(PIN_BTN2)) {
    delay(50);
    int state = digitalRead(PIN_BTN2);
    if (state != btn2State) {
      btn2State = state;
      if (state == LOW) {
        Serial.println("nut nhan 2 duoc nhan");
        digitalWrite(PIN_LED2, HIGH);
        client.publish("caller/01/gpio/input/2", "1");
      } else {
        Serial.println("nut nhan 2 duoc khong duoc nhan");
        digitalWrite(PIN_LED2, LOW);
        client.publish("caller/01/gpio/input/2", "0");
      }
    }
  }
}