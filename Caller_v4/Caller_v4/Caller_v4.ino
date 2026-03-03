#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Arduino_JSON.h>
#include <AsyncTCP.h>
#include <HTTPClient.h>
#include "LittleFS.h"
#include <PubSubClient.h>
#include <ElegantOTA.h>

#define ledPin1 16
#define ledPin2 13
#define buttonPin1 26
#define buttonPin2 27
#define groundPin 23
#define one_p 1000
#define half_p 500
#define checkaliveTimeout 5000

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
WiFiClient espClient;
PubSubClient client(espClient);

const char* softAPSsid = "Caller_";
const char* softAPPassword = "Seehan@1234";
const char* ssidPath = "/ssid.txt";
const char* passPath = "/pass.txt";
const char* ipPath = "/ip.txt";
const char* gatewayPath = "/gateway.txt";
const char* workingModePath = "/workingMode.txt";
const char* btn1ApiPath = "/btn1Api.txt";
const char* btn2ApiPath = "/btn2Api.txt";
const char* btn1ApiBodyPath = "/btn1ApiBody.txt";
const char* btn2ApiBodyPath = "/btn2ApiBody.txt";
const char* btn1IDPath = "/btn1ID.txt";
const char* btn2IDPath = "/btn2ID.txt";
const char* btn1EnablePath = "/btn1Enable.txt";
const char* btn2EnablePath = "/btn2Enable.txt";
const char* callerNamePath = "/callerName.txt";
const char* ipSystemModePath = "/ipSystemMode.txt";
const char* btn1ModePath = "/btn1Mode.txt";
const char* btn2ModePath = "/btn2Mode.txt";
bool wifiSetup = false;
bool button1Pressed = false;
bool button2Pressed = false;
bool ledToggleState = false;
bool previousButton1State = false;
bool previousButton2State = false;
bool upStart = true;
bool workingMode = false;   // false: single; true: system
bool btn1Enable = false;
bool btn2Enable = false;
bool tabChange = false;
bool enableSystemMode = true;
bool infopub = true;
// unsigned long previousMillis = 0;
unsigned long previousToggleMillis = 0;
unsigned long updateData = 0;
unsigned long previousMillisReconnect = 0;
unsigned long previousMillisSent = 0;
unsigned long previousBlinkMillis = 0;
unsigned long ota_progress_millis = 0;
// unsigned int onTab = 0;
byte onTab = 0;
String btn1ID, btn2ID;
String tempData = "0";
String btn1Api, btn2Api, btn1ApiBody, btn2ApiBody;
String wifiname, wifipassword, ipaddr, gateway;
String callerName, btn1Mode, btn2Mode, ipSystemMode;
String contentJson = String("None");
String sendStatus = String("None");

IPAddress localIP;
IPAddress localGateway;
IPAddress subnet(255,255,255,0);
IPAddress softAPipaddr(192,168,12,1);
IPAddress softAPgateway(192,168,12,1);
IPAddress softAPsubnet(255,255,255,0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(8, 8, 4, 4);

JSONVar readings;

String updateNetworkData(){
  readings["apwifiName"] = WiFi.softAPSSID();
  readings["apIpAddr"] = WiFi.softAPIP().toString();
  readings["apMacAddr"] = WiFi.softAPmacAddress();
  readings["staWifiName"] = wifiname; 
  readings["staSignalStrength"] = WiFi.RSSI();
  readings["staIpAddr"] = ipaddr;
  readings["staMacAddr"] = WiFi.macAddress();
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

String updateIOData() {
  readings["btn1ID"] = btn1ID;
  readings["btn2ID"] = btn2ID;
  readings["btn1Enable"] = btn1Enable;
  readings["btn2Enable"] = btn2Enable;
  readings["btn1State"] = button1Pressed;
  readings["btn2State"] = button2Pressed;
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

String updateFunctionData() {
  readings["workingMode"] = workingMode?1:0;
  readings["btn1Api"] = btn1Api;
  readings["btn2Api"] = btn2Api;
  readings["btn1ApiBody"] = btn1ApiBody;
  readings["btn2ApiBody"] = btn2ApiBody;
  readings["callerName"] = callerName;
  readings["ipSystemMode"] = ipSystemMode;
  readings["btn1Mode"] = btn1Mode;
  readings["btn2Mode"] = btn2Mode;
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

// Output to log data
String LogData() {
  readings["bodyJson"] = contentJson;
  readings["statusJson"] = sendStatus;
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

// Load data from SPIFFS
void initLittleFS() {
  if(!LittleFS.begin()) {
    return;
  }
}

String readFile(fs::FS &fs, const char * path){
  // Serial.printf("Reading file: %s\r\n", path);
  File file = fs.open(path);
  if(!file || file.isDirectory()){
    // // Serial.println("- failed to open file for reading");
    return String();
  }
  String fileContent;
  // // Serial.print("- read from file:");
  while(file.available()){
      fileContent = file.readStringUntil('\n');
      // // Serial.println(fileContent);
      break;
  }
  file.close();
  return fileContent;
}

void writeFile(fs::FS &fs, const char * path, const char * message){
  // // Serial.printf("Writing file: %s\r\n", path);
  File file = fs.open(path, FILE_WRITE);
  if(!file){
      // // Serial.println("- failed to open file for writing");
      return;
  }
  if(file.print(message)){
      // // Serial.println("- file written");
  } else {
      // // Serial.println("- write failed");
  }
  file.close();
}

void notifyClients() {
  ws.textAll(updateNetworkData());
  ws.textAll(updateIOData());
  ws.textAll(updateFunctionData());
  ws.textAll(LogData());
}

bool stringsAreEqual(const char* str1, const char* str2) {
  return strcmp(str1, str2) == 0;
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = '\0';
    char* message = (char*)data;
    // // Serial.print("receive data: ");
    // // Serial.println(message);
    if (stringsAreEqual(message, "single")){
      workingMode = false;
      writeFile(LittleFS, workingModePath, "0");
    }
    else if (stringsAreEqual(message, "system")){
      workingMode = true;
      writeFile(LittleFS, workingModePath, "1");
    }
    if (stringsAreEqual(message, "getBoardInfor")){
      notifyClients();
    }
    if (strstr(message, "Button 1:")){
      btn1ID = String(message).substring(9);
      writeFile(LittleFS, btn1IDPath, btn1ID.c_str());
    }
    else if (strstr(message, "Button 2:")){
      btn2ID = String(message).substring(9);
      writeFile(LittleFS, btn2IDPath, btn2ID.c_str());
    }
    if (stringsAreEqual(message, "btn1Enable")){
      btn1Enable = true;
      writeFile(LittleFS, btn1EnablePath, "1");
    }
    else if (stringsAreEqual(message, "btn1Disable")){
      btn1Enable = 0;
      writeFile(LittleFS, btn1EnablePath, "0");
    }
    if (stringsAreEqual(message, "btn2Enable")){
      btn2Enable = true;
      writeFile(LittleFS, btn2EnablePath, "1");
    }
    else if (stringsAreEqual(message, "btn2Disable")){
      btn2Enable = 0;
      writeFile(LittleFS, btn2EnablePath, "0");
    }
    if (strstr(message, "apiUrl")){
      tempData = message;
    }
    if (stringsAreEqual(message, "getNetwork")){
      onTab = 1;
    }
    else if (stringsAreEqual(message, "getIO")){
      onTab = 2;
      tabChange = true;
    }
    else if (stringsAreEqual(message, "getFunction")){
      onTab = 3;
      tabChange = true;
    }
    if (strstr(message, "callerName:")){
      callerName = String(message).substring(11);
      writeFile(LittleFS, callerNamePath, callerName.c_str());
    }
    if (strstr(message, "ipSystemMode:")){
      ipSystemMode = String(message).substring(13);
      writeFile(LittleFS, ipSystemModePath, ipSystemMode.c_str());
      Serial.println(ipSystemMode);
    }
    if (strstr(message, "btn1pickup")){
      btn1Mode = "1";
      writeFile(LittleFS, btn1ModePath, btn1Mode.c_str());
      Serial.println(btn1Mode);
    }
    else if (strstr(message, "btn1confirm")){
      btn1Mode = "2";
      writeFile(LittleFS, btn1ModePath, btn1Mode.c_str());
      Serial.println(btn1Mode);
    }
    // else if (strstr(message, "btn1cancel")){
    //   btn1Mode = String(message).substring(11);
    //   writeFile(LittleFS, btn1ModePath, btn1Mode.c_str());
    // }

    if (strstr(message, "btn2pickup")){
      btn2Mode = "1";
      writeFile(LittleFS, btn2ModePath, btn2Mode.c_str());
      Serial.println(btn2Mode);
    }
    else if (strstr(message, "btn2confirm")){
      btn2Mode = "2";
      writeFile(LittleFS, btn2ModePath, btn2Mode.c_str());
      Serial.println(btn2Mode);
    }
  }
}

void eventHandler(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      // // Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      // // Serial.printf("WebSocket client #%u disconnected\n", client->id());
      onTab = 0;
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

// Initialize WiFi
void initWiFi() {
  if(wifiname == "" || ipaddr == ""){
    // Serial.println("Setting AP (Access Point)");
    WiFi.softAPConfig(softAPipaddr, softAPgateway, softAPsubnet);
    WiFi.softAP(softAPSsid + WiFi.softAPmacAddress(), softAPPassword);
    wifiSetup = false;
    return;
  }
  WiFi.mode(WIFI_MODE_APSTA);
  localIP.fromString(ipaddr.c_str());
  localGateway.fromString(gateway.c_str());
  if (!WiFi.config(localIP, localGateway, subnet, primaryDNS, secondaryDNS)){
    // Serial.println("STA Failed to configure");
  }
  WiFi.begin(wifiname, wifipassword);
  // Serial.println("Connecting to WiFi...");
  unsigned long currentMillis = millis();
  bool ledState = LOW;
  byte countTimeout = 0;
  while(WiFi.status() != WL_CONNECTED) {
    if (millis() - currentMillis >= 500) {
      // Serial.println("Failed to connect.");
      digitalWrite(ledPin1, ledState);
      digitalWrite(ledPin2, ledState);
      ledState = !ledState;
      countTimeout++;
      if (countTimeout > 19){
        wifiSetup = false;
        WiFi.softAPConfig(softAPipaddr, softAPgateway, softAPsubnet);
        WiFi.softAPConfig(softAPipaddr, softAPgateway, softAPsubnet);
        WiFi.mode(WIFI_MODE_AP);
        // Serial.println("Setting AP (Access Point)");
        WiFi.softAPConfig(softAPipaddr, softAPgateway, softAPsubnet);
        WiFi.softAP(softAPSsid + WiFi.softAPmacAddress(), softAPPassword);
        return;
      }
      currentMillis = millis();
    }
  }
  half_period();
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
  wifiSetup = true;
}

// Handle buttons press
void IRAM_ATTR handleButton1Press() {
  if (digitalRead(buttonPin1) == LOW) {
    button1Pressed = true;
  } else {
    button1Pressed = false;
  }
}

void IRAM_ATTR handleButton2Press() {
  if (digitalRead(buttonPin2) == LOW) {
    button2Pressed = true;
  } else {
    button2Pressed = false;
  }
}

void handleNewClient(AsyncWebServerRequest* request){
  request->send(LittleFS, "/index.html", "text/html");
}

void handleSetupWifi(AsyncWebServerRequest *request){
  if (request == nullptr) {
    // Serial.println("Request is null");
    return;
  }
  if (request->hasParam("wifiname", true)) {
    wifiname = request->getParam("wifiname",true)->value();
    // Serial.println("Received wifi name: " + wifiname);
    writeFile(LittleFS, ssidPath, wifiname.c_str());
  }
  if (request->hasParam("wifipassword", true)){
    wifipassword = request->getParam("wifipassword",true)->value();
    // Serial.println("Received wifi password: " + wifipassword);
    writeFile(LittleFS, passPath, wifipassword.c_str());
  }
  if (request->hasParam("ipaddr", true)){
    ipaddr = request->getParam("ipaddr",true)->value();
    // Serial.println("Received wifi ip address: " + ipaddr);
    writeFile(LittleFS, ipPath, ipaddr.c_str());
  }
  if (request->hasParam("gateway", true)){
    gateway = request->getParam("gateway",true)->value();
    // Serial.println("Received wifi gateway: " + gateway);
    writeFile(LittleFS, gatewayPath, gateway.c_str());
  }
    request->send(200, "text/html", wifiname + " + " + wifipassword + "<h1>Connect to new wifi network and config caller via IP address: " + ipaddr + "</h1><a href=\"/\">Return to Home Page</a>");
    delay(3000);
    ESP.restart();
}

void setup() {
  Serial.begin(115200);
  initLittleFS();

  pinMode(ledPin1, OUTPUT);
  digitalWrite(ledPin1, LOW);
  pinMode(ledPin2, OUTPUT);
  digitalWrite(ledPin2, LOW);
  pinMode(groundPin, OUTPUT);
  digitalWrite(groundPin, LOW);
  pinMode(buttonPin1, INPUT_PULLUP);
  pinMode(buttonPin2, INPUT_PULLUP);
  attachInterrupt(buttonPin1, handleButton1Press, CHANGE);
  attachInterrupt(buttonPin2, handleButton2Press, CHANGE);

  // Load values saved in LittleFS
  wifiname = readFile(LittleFS, ssidPath);
  wifipassword = readFile(LittleFS, passPath);
  ipaddr = readFile(LittleFS, ipPath);
  gateway = readFile(LittleFS, gatewayPath);
  workingMode = (readFile(LittleFS, workingModePath) == "1")?true:false;
  btn1Api = readFile(LittleFS, btn1ApiPath);
  btn2Api = readFile(LittleFS, btn2ApiPath);
  btn1ApiBody = readFile(LittleFS, btn1ApiBodyPath);
  btn2ApiBody = readFile(LittleFS, btn2ApiBodyPath);
  btn1ID = readFile(LittleFS, btn1IDPath);
  btn2ID = readFile(LittleFS, btn2IDPath);
  btn1Enable = (readFile(LittleFS, btn1EnablePath) == "1")?true:false;
  btn2Enable = (readFile(LittleFS, btn2EnablePath) == "1")?true:false;
  callerName = readFile(LittleFS, callerNamePath);
  ipSystemMode = readFile(LittleFS, ipSystemModePath);
  btn1Mode = readFile(LittleFS, btn1ModePath);
  btn2Mode = readFile(LittleFS, btn2ModePath);

  client.setServer(ipSystemMode.c_str(), 1883);
  client.setCallback(callback);


  initWiFi();

  ws.onEvent(eventHandler);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/index.html", "text/html"); });
  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/style.css", "text/css"); });
  server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/script.js", "text/javascript"); });
  server.on("/submit", HTTP_POST, handleSetupWifi);
  server.begin();

  ElegantOTA.begin(&server);    // Start ElegantOTA
  ElegantOTA.setAuth("admin", "admin");
  // ElegantOTA callbacks
  ElegantOTA.onStart(onOTAStart);
  ElegantOTA.onProgress(onOTAProgress);
  ElegantOTA.onEnd(onOTAEnd);
}

void loop() {
  if (tempData != "0"){
    JSONVar jsonString = JSON.parse(tempData);
    JSONVar jsonBody = jsonString["body"];

    const char* button = jsonString["button"];
    const char* apiUrl = jsonString["apiUrl"];
    if (strcmp(button, "Button 1") == 0) {
      btn1Api = apiUrl;
      btn1ApiBody = JSON.stringify(jsonBody);
      writeFile(LittleFS, btn1ApiPath, apiUrl);
      writeFile(LittleFS, btn1ApiBodyPath, btn1ApiBody.c_str());
      half_period();
}
    else if (strcmp(button, "Button 2") == 0) {
      btn2Api = apiUrl;
      btn2ApiBody = JSON.stringify(jsonBody);
      writeFile(LittleFS, btn2ApiPath, apiUrl);
      writeFile(LittleFS, btn2ApiBodyPath, btn2ApiBody.c_str());
      half_period();
  }
  }

  // check Mode System
  if (workingMode){
    if (!client.connected()) {
      reconnect();
    }
    client.loop();

    JSONVar myObject;
    myObject["IP"] = ipaddr;
    myObject["Name"] = callerName;
    myObject["ButtonID1"] = "100001";
    myObject["ButtonID2"] = "100002";

    // Convert JSON object to string
    String jsonString = JSON.stringify(myObject);

    if (millis() - previousMillisSent >= 5000){
      client.publish((callerName + "/info").c_str(), jsonString.c_str());
      previousMillisSent = millis();
    }

    // if (infopub){
    //   client.publish((callerName + "/info").c_str(), jsonString.c_str());
    //   infopub = false;
    // }
    
    if (enableSystemMode){
      if (previousButton1State != button1Pressed){
        if (button1Pressed){
          digitalWrite(ledPin1, HIGH);
          ws.textAll(updateIOData());
          client.publish((callerName + "/button").c_str(), ("100001-"+btn1Mode).c_str());
        }
        else {
          digitalWrite(ledPin1, LOW);
          ws.textAll(updateIOData());
        }
        previousButton1State = button1Pressed;
      }

      if (previousButton2State != button2Pressed){
        if (button2Pressed) {
          digitalWrite(ledPin2, HIGH);
          ws.textAll(updateIOData());
          client.publish((callerName + "/button").c_str(), ("100002-"+btn2Mode).c_str());
        }
        else {
          digitalWrite(ledPin2, LOW);
          ws.textAll(updateIOData());
        }
        previousButton2State = button2Pressed;
      }
      
    }
  }
  // check Mode Single
  else{
    // button 1
    if (previousButton1State != button1Pressed){
      if (button1Pressed){
        digitalWrite(ledPin1, HIGH);
        notifyClients();
      }
      else {
        digitalWrite(ledPin1, LOW);
        notifyClients();
        if (btn1Enable && wifiSetup){
          if ((btn1ApiBody.length() != 0) && (btn1Api.length() != 0)){
            JSONVar body = JSON.parse(btn1ApiBody);
            body["reqCode"] = btn1ID + (String)random(0, 9999999);
            sendJsonData(btn1Api, JSON.stringify(body));
            ws.textAll(LogData());
            contentJson = String("None");
            sendStatus = String("None");
            ws.textAll(LogData());
          }
        }
      }
      previousButton1State = button1Pressed;
    }

    // button 2
    if (previousButton2State != button2Pressed){
      if (button2Pressed) {
        digitalWrite(ledPin2, HIGH);
        notifyClients();
      }
      else {
        digitalWrite(ledPin2, LOW);
        notifyClients();
        if (btn2Enable && wifiSetup){
          if ((btn2ApiBody.length() != 0) && (btn2Api.length() != 0)){
            JSONVar body = JSON.parse(btn2ApiBody);
            body["reqCode"] = btn2ID + (String)random(0, 9999999);
            sendJsonData(btn2Api, JSON.stringify(body));
            ws.textAll(LogData());
            contentJson = String("None");
            sendStatus = String("None");
            ws.textAll(LogData());
          }
        }
      }
      previousButton2State = button2Pressed;
    }
  }

  if (onTab == 1){
    if (millis() - updateData > one_p){
      ws.textAll(updateNetworkData());
      updateData = millis();
    }
  }
  else if ((onTab == 2) && (tabChange == true)){
    ws.textAll(updateIOData());
    tabChange = false;
  }
  else if ((onTab == 3) && (tabChange == true)){
    ws.textAll(updateFunctionData());
    tabChange = false;
  }

  // check if wifi is connected or not
  if(wifiSetup) {
    ElegantOTA.loop();
  }
  else{
    if (millis() - previousToggleMillis >= 1000){
      ledToggleState = !ledToggleState;
      digitalWrite(ledPin1, ledToggleState);
      digitalWrite(ledPin2, ledToggleState);
      previousToggleMillis = millis();
    }
  }

  if ((WiFi.status() != WL_CONNECTED) && (millis() - previousMillisReconnect >= 20000)) {
    wifiSetup = false;
    initWiFi();
    previousMillisReconnect = millis();
  }

  ws.cleanupClients();
  if (upStart){
    half_period();
    upStart = false;
  }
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

void one_period() {
  byte loop_count = 0;
  unsigned long previousMillis1 = 0;
  bool led_state = LOW;
  while (loop_count < 11) {
    if (millis() - previousMillis1 >= one_p) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = millis();
      loop_count++;
    }
  }
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}

void half_period() {
  byte loop_count = 0;
  unsigned long previousMillis1 = 0;
  bool led_state = LOW;
  while (loop_count < 6) {
    if (millis() - previousMillis1 >= half_p) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = millis();
      loop_count++;
    }
  }
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}

void failAlarm(){
  byte loop_count = 0;
  unsigned long previousMillis1 = 0;
  bool led_state = LOW;
  while (loop_count < 13) {
    if (millis() - previousMillis1 >= 250) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = millis();
      loop_count++;
    }
  }
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}

void sendJsonData(String apiUrl, String Stringjson) {
  contentJson = Stringjson;
  Serial.print("Json data: ");
  Serial.println(Stringjson);
  Serial.print("ServerName: ");
  Serial.println(apiUrl);
  HTTPClient http;
  if(!http.begin(apiUrl)){
    Serial.println("Failed to start HTTP connection");
    return;
  }
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(Stringjson);
  
  Serial.print("POST result: ");
  Serial.println(httpResponseCode);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println(httpResponseCode); 
    Serial.println(response);
    if (httpResponseCode >= 200){
      sendStatus = String("Success");
      one_period();
    }
    else{
      failAlarm();
    }
  } else {
    Serial.print("Error on sending POST: ");
    Serial.println(http.errorToString(httpResponseCode).c_str());
    sendStatus = String("Failed");
    failAlarm();
  }
  http.end();
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();

  if (String(topic) == (callerName + "/enable")) {
    if ((char)payload[0] == '1') {
      enableSystemMode = true;
    } else {
      enableSystemMode = false;
    }
  }

}

void reconnect() {
  while (!client.connected()) {
    // Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP32Client")) {
      Serial.println("connected");
      client.subscribe((callerName + "/enable").c_str());
      // client.subscribe((callerName + "/checkalive").c_str());
    } else {
      // Serial.print("failed, rc=");
      // Serial.print(client.state());
    }

    if (millis() - previousBlinkMillis >= 1000) {
      digitalWrite(ledPin1, !digitalRead(ledPin1));
      digitalWrite(ledPin2, !digitalRead(ledPin2));
      previousBlinkMillis = millis();
    }
    // Serial.println("Disconnect");
  }
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}