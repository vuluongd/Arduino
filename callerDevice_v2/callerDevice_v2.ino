/**
 * @file callerDevice_v2.ino
 * @version 0.1
 * @date 2024-07-16
 */
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Arduino_JSON.h>
#include <AsyncTCP.h>
#include <HTTPClient.h>
#include "LittleFS.h"
#include <ElegantOTA.h>
// Define debounce delay in milliseconds
#define DEBOUNCE_DELAY 80

// Pin assignments for LEDs and buttons
#define buttonPin1 26
#define buttonPin2 27
#define ledPin1 16
#define ledPin2 13

// Initialize AsyncWebServer instance on port 80
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Constants for parameter names in HTTP POST requests
const char* SSID_INPUT = "ssid";
const char* IP_INPUT = "ip";
const char* GATEWAY_INPUT = "gateway";
const char* PASS_INPUT = "pass";
const char* PASS2_INPUT = "pass2";

// File paths for storing configuration data
const char* ssidPath = "/ssid.txt";
const char* passPath = "/pass.txt";
const char* ipPath = "/ip.txt";
const char* gatewayPath = "/gateway.txt";
const char* button1Check = "/button1_check.txt";
const char* button2Check = "/button2_check.txt";
const char* button1Name = "/name_button1.txt";
const char* button2Name = "/name_button2.txt";
const char* singleMode = "/single_mode.txt";
const char* systemMode = "/system_mode.txt";
const char* apiURL = "/API_url.txt";
const char* jsonAPI1 = "/JSON_1.txt";
const char* jsonAPI2 = "/JSON_2.txt";
const char* deviceName = "/device_name.txt";

// Variables for storing configuration and state data
String ssid, pass, ip, gateway, json1, json2, serverName, deviceName_var;
IPAddress localIP;
IPAddress localGateway;
IPAddress subnet(255, 255, 255, 0);               // Subnet mask for the network
IPAddress primaryDNS(8, 8, 8, 8);               // Primary DNS server
IPAddress secondaryDNS(8, 8, 4, 4);             // Secondary DNS server

// State and control variables
bool wifiSetup = false;
bool button1Pressed = false;
bool button2Pressed = false;
bool ledToggleState = false;
bool previousButton1State = false;
bool previousButton2State = false;
bool Enablebtn1 = false;
bool Enablebtn2 = false;
bool EnableSingleMode = false;
bool EnableSystemMode = false;

// Timing variables
unsigned long previousMillis = 0;
unsigned long lastDebounceTime1 = 0;
unsigned long lastDebounceTime2 = 0;
unsigned long previousToggleMillis = 0;

// Interval constants for LED blinking
const long interval = 10000;
const long one_p = 1000;                        // Duration of one period (1 second)
const long half_p = 500;                        // Duration of half period (0.5 seconds)
int state1 = 0, state2 = 0;

// State counters for single mode
unsigned int counter1 = 1, counter2 = 1;

void one_period();                              // Function prototype for handling actions in one period
void half_period();                             // Function prototype for handling actions in half period

JSONVar readings;                               // JSON object for storing device information

/**
 * @brief Constructs a JSON string containing various system and configuration information.
 * 
 * @return String JSON string containing system and configuration information.
 */
String getInfor()
{
  readings["apwifiName"] = WiFi.softAPSSID();                           // Access Point (AP) WiFi name
  readings["apIpAddr"] = WiFi.softAPIP().toString();                    // AP IP address
  readings["apMacAddr"] = WiFi.softAPmacAddress();                      // AP MAC address
  readings["staWifiName"] = WiFi.SSID();                                // Station (STA) WiFi name
  readings["staSignalStrength"] = WiFi.RSSI();                          // Station signal strength
  readings["staIpAddr"] = WiFi.localIP().toString();                    // STA IP address
  readings["staMacAddr"] = WiFi.macAddress();                           // STA MAC address
  readings["btn1State"] = state1;                                       // Button 1 state
  readings["btn2State"] = state2;                                       // Button 2 state
  readings["btn1Name"] = readFile(LittleFS, button1Name);               // Read button 1 name from file
  readings["btn2Name"] = readFile(LittleFS, button2Name);               // Read button 2 name from file
  readings["activecheckbtn1"] = readFile(LittleFS, button1Check);       // Read button 1 active state from file
  readings["activecheckbtn2"] = readFile(LittleFS, button2Check);       // Read button 2 active state from file
  readings["singleModeCheck"] = readFile(LittleFS, singleMode);         // Read single mode state from file
  readings["systemModeCheck"] = readFile(LittleFS, systemMode);         // Read system mode state from file
  readings["deviceName"] = readFile(LittleFS, deviceName);              // Read device name from file
  readings["apiURL"] = readFile(LittleFS, apiURL);                      // Read API URL from file

  // Update global variables
  deviceName_var = readFile(LittleFS, deviceName);                      // Device name
  serverName = readFile(LittleFS, apiURL);                              // API URL
  Enablebtn1 = (bool)readFile(LittleFS, button1Check).toInt();          // Button 1 check state
  Enablebtn2 = (bool)readFile(LittleFS, button2Check).toInt();          // Button 2 check state
  EnableSingleMode = (bool)readFile(LittleFS, singleMode).toInt();      // Single mode check state
  EnableSystemMode = (bool)readFile(LittleFS, systemMode).toInt();      // System mode check state

  // Convert JSON object to string
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

/**
 * @brief Initializes LittleFS file system.
 * 
 * This function mounts the LittleFS file system and prints a message indicating success or failure.
 */
void initLittleFS() {
  if (!LittleFS.begin(true)) {
    Serial.println("An error has occurred while mounting LittleFS");
  }
  Serial.println("LittleFS mounted successfully");
}

/**
 * @brief Reads content from a specified file in the LittleFS file system.
 * 
 * @param fs Reference to the LittleFS file system instance.
 * @param path Path of the file to read.
 * @return String Content read from the file. Empty string if file read fails.
 */
String readFile(fs::FS &fs, const char * path){
  //Serial.printf("Reading file: %s\r\n", path);

  File file = fs.open(path);
  if(!file || file.isDirectory()){
    Serial.println("- failed to open file for reading");
    return String();
  }
  
  String fileContent;
  while(file.available()){
    fileContent = file.readStringUntil('\n');
    //Serial.println(fileContent);
    break;     
  }
  return fileContent;
}

/**
 * @brief Writes content to a specified file in the LittleFS file system.
 * 
 * @param fs Reference to the LittleFS file system instance.
 * @param path Path of the file to write.
 * @param message Content to write into the file.
 */
void writeFile(fs::FS &fs, const char * path, const char * message){
  //Serial.printf("Writing file: %s\r\n", path);

  File file = fs.open(path, FILE_WRITE);
  if(!file){
    Serial.println("- failed to open file for writing");
    return;
  }
  if(file.print(message)){
    //Serial.println(message);
    //Serial.println("- file written");
  } else {
    Serial.println("- frite failed");
  }
}

/**
 * @brief Notifies all WebSocket clients with system information and button states.
 * 
 * Uses WebSocket to broadcast JSON-formatted system information and current button states to all connected clients.
 */
void notifyClients() {
  ws.textAll(getInfor());
  ws.textAll(String(state1));
}

/**
 * @brief Handles incoming WebSocket events.
 * 
 * @param server Pointer to the AsyncWebSocket server instance.
 * @param client Pointer to the AsyncWebSocketClient triggering the event.
 * @param type Type of WebSocket event.
 * @param arg Additional argument associated with the event.
 * @param data Pointer to the data received (if any).
 * @param len Length of the received data.
 */
void onWebSocketEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    handleWebSocketMessage(arg, data, len);
  }
}

/**
 * @brief Handles incoming WebSocket messages and performs corresponding actions based on message content.
 * 
 * @param arg Pointer to AwsFrameInfo structure containing WebSocket frame information.
 * @param data Pointer to the data received in the WebSocket message.
 * @param len Length of the data received.
 */
void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;

    // Ensure the received message is complete, textual, and matches the expected length
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        data[len] = 0;    // Null-terminate the data buffer for string operations

        // Handle button name updates
        if (strncmp((char*)data, "Button 1:", 9) == 0) {
          char *buttonName = (char*)data + 9;
          writeFile(LittleFS, button1Name, buttonName);
        }
        else if(strncmp((char*)data, "Button 2:", 9) == 0) {
          char *buttonName = (char*)data + 9;
          writeFile(LittleFS, button2Name, buttonName);
        }

        // Handle button state updates
        if (strcmp((char*)data, "checkbtn1") == 0) {
          writeFile(LittleFS, button1Check, "1");
          Enablebtn1 = true;
        }
        else if (strcmp((char*)data, "uncheckbtn1") == 0) {
          writeFile(LittleFS, button1Check, "0");
          Enablebtn1 = false;
        }
        
        if (strcmp((char*)data, "checkbtn2") == 0) {
          writeFile(LittleFS, button2Check, "1");
          Enablebtn2 = true;
        }
        else if (strcmp((char*)data, "uncheckbtn2") == 0) {
          writeFile(LittleFS, button2Check, "0");
          Enablebtn2 = false;
        }

        // Handle mode selection updates
        if (strcmp((char*)data, "checksingleMode") == 0) {
          writeFile(LittleFS, singleMode, "1");
          writeFile(LittleFS, systemMode, "0");
          EnableSingleMode = true;
          EnableSystemMode = false;
        }
        else if (strcmp((char*)data, "unchecksingleMode") == 0) {
          writeFile(LittleFS, singleMode, "0");
          EnableSingleMode = false;
        }
        
        if (strcmp((char*)data, "checksystemMode") == 0) {
          writeFile(LittleFS, singleMode, "0");
          writeFile(LittleFS, systemMode, "1");
          EnableSingleMode = false;
          EnableSystemMode = true;
        }
        else if (strcmp((char*)data, "unchecksystemMode") == 0) {
          writeFile(LittleFS, systemMode, "0");
          EnableSystemMode = false;
        }

        // Handle API URL update
        if (strncmp((char*)data, "apiURL:", 7) == 0) {
          char *URL = (char*)data + 7;
          writeFile(LittleFS, apiURL, URL);
          serverName = URL;
        }

        // Handle JSON data updates
        if (strncmp((char*)data, "JSON1:", 6) == 0) {
          char *json1 = (char*)data + 6;
          writeFile(LittleFS, jsonAPI1, json1);
        }
        else if (strncmp((char*)data, "JSON2:", 6) == 0) {
          char *json2 = (char*)data + 6;
          writeFile(LittleFS, jsonAPI2, json2);
        }

        // Handle device name update
        if (strncmp((char*)data, "deviceName:", 11) == 0) {
          char *name_var = (char*)data + 11;
          writeFile(LittleFS, deviceName, name_var);
          deviceName_var = name_var;
        }

        // Respond with system information to all WebSocket clients
        if (strcmp((char*)data, "getBoardInfor") == 0) {
            ws.textAll(getInfor()); // Assuming ws.textAll sends a text message to all connected clients
        }
    }
}

/**
 * @brief Initializes WiFi connection with specified SSID and IP configuration.
 * 
 * Attempts to connect to WiFi using the provided SSID and password, and configures
 * the static IP address and gateway if provided. Sends system information to WebSocket
 * clients upon successful connection.
 * 
 * @return true if WiFi connection is successfully established, false otherwise.
 */
bool initWiFi() {

  // Check if SSID or IP address is undefined
  if(ssid=="" || ip==""){
    Serial.println("Undefined SSID or IP address.");
    return false;
  }

  // Set WiFi mode to station (STA)
  WiFi.mode(WIFI_STA);

  // Convert IP address and gateway from string to IPAddress
  localIP.fromString(ip.c_str());
  localGateway.fromString(gateway.c_str());

  // Attempt to configure WiFi with static IP settings
  if (!WiFi.config(localIP, localGateway, subnet, primaryDNS, secondaryDNS)){
    Serial.println("STA Failed to configure");
    return false;
  }

  // Begin connection to WiFi network
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.println("Connecting to WiFi...");

  // Initialize time tracking for connection attempt
  unsigned long currentMillis = millis();
  previousMillis = currentMillis;

  // Wait for WiFi connection to establish
  while(WiFi.status() != WL_CONNECTED) {
    currentMillis = millis();
    // Check connection timeout
    if (currentMillis - previousMillis >= interval) {
      Serial.println("Failed to connect.");
      return false;
    }
  }

  // WiFi connection established
  Serial.println(WiFi.localIP());
  wifiSetup = true;

  // Notify WebSocket clients with updated system information
  ws.textAll(getInfor());

  return true;
}

/**
 * @brief Interrupt service routine to handle button 1 press event with debounce.
 * 
 * Detects button press on buttonPin1 with debouncing to avoid multiple triggers
 * from a single press. Sets the global flag button1Pressed accordingly.
 */
void IRAM_ATTR handleButton1Press() {
  unsigned long currentTime = millis();

  // Check debounce delay
  if ((currentTime - lastDebounceTime1) > DEBOUNCE_DELAY) {
    // Check if buttonPin1 is pressed
    if (digitalRead(buttonPin1) == LOW) {                     
      button1Pressed = true;                    // Button 1 is pressed
    } else {
      button1Pressed = false;                   // Button 1 is released  
    }
    lastDebounceTime1 = currentTime;            // Update last debounce time
  }
}

/**
 * @brief Interrupt service routine to handle button 2 press event with debounce.
 * 
 * Detects button press on buttonPin2 with debouncing to avoid multiple triggers
 * from a single press. Sets the global flag button2Pressed accordingly.
 */
void IRAM_ATTR handleButton2Press() {
  unsigned long currentTime = millis();

  // Check debounce delay
  if ((currentTime - lastDebounceTime2) > DEBOUNCE_DELAY) {
    if (digitalRead(buttonPin2) == LOW) {
      button2Pressed = true;                      // Button 2 is pressed
    } else {
      button2Pressed = false;                     // Button 2 is released
    }
    lastDebounceTime2 = currentTime;              // Update last debounce time
  }
}

void setup() {
  // Serial port for debugging purposes
  Serial.begin(115200);
  
  // Initialize LittleFS file system
  initLittleFS();

  // Configure LED pins
  pinMode(ledPin1, OUTPUT);
  digitalWrite(ledPin1, LOW);

  pinMode(ledPin2, OUTPUT);
  digitalWrite(ledPin2, LOW);
  
  // Configure button pins with internal pull-up resistors and attach interrupts
  pinMode(buttonPin1, INPUT_PULLUP);
  attachInterrupt(buttonPin1, handleButton1Press, CHANGE);

  pinMode(buttonPin2, INPUT_PULLUP);
  attachInterrupt(buttonPin2, handleButton2Press, CHANGE);

  // Load values saved in LittleFS for initial setup
  ssid = readFile(LittleFS, ssidPath);
  pass = readFile(LittleFS, passPath);
  ip = readFile(LittleFS, ipPath);
  gateway = readFile(LittleFS, gatewayPath);
  Serial.println(ssid);
  Serial.println(pass);
  Serial.println(ip);
  Serial.println(gateway);

  // Initialize WebSocket event handler
  ws.onEvent(onWebSocketEvent);
  server.addHandler(&ws);

  // Start LED blinking routine
  half_period();

  // Attempt to connect to WiFi
  if(initWiFi()) {

    // Routes for serving web pages and resources in STA mode
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->send(LittleFS, "/index.html", "text/html");
    });
    
    server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
      request->send(LittleFS, "/style.css", "text/css");
    });

    server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->send(LittleFS, "/script.js", "application/javascript");
    });
    
    // Handle configuration settings via POST request
    server.on("/config", HTTP_POST, [](AsyncWebServerRequest *request) {
      int params = request->params();
      for(int i=0;i<params;i++){
        const AsyncWebParameter* p = request->getParam(i);
        if(p->isPost()){
          if (p->name() == SSID_INPUT) {
            ssid = p->value().c_str();
            Serial.print("SSID set to: ");
            Serial.println(ssid);
            writeFile(LittleFS, ssidPath, ssid.c_str());
          }
          if (p->name() == IP_INPUT) {
            ip = p->value().c_str();
            Serial.print("IP Address set to: ");
            Serial.println(ip);
            writeFile(LittleFS, ipPath, ip.c_str());
          }
          if (p->name() == GATEWAY_INPUT) {
            gateway = p->value().c_str();
            Serial.print("Gateway set to: ");
            Serial.println(gateway);
            writeFile(LittleFS, gatewayPath, gateway.c_str());
          }
          if (p->name() == PASS_INPUT) {
            pass = p->value().c_str();
            Serial.print("Password set to: ");
            Serial.println(pass);
            writeFile(LittleFS, passPath, pass.c_str());
          }
          if (p->name() == PASS2_INPUT) {
            // Empty
          }
        }
      }
      request->send(200, "text/plain", "Done. Device will restart, connect to your router and go to IP address: " + ip);
      delay(3000);
      ESP.restart();  // Restart the device to apply new settings
    });
    server.begin();
  } 
  
  else {

    // Configure device as Access Point (AP) mode if WiFi connection fails
    Serial.println("Setting AP (Access Point)");
    WiFi.mode(WIFI_AP);
    String mac = WiFi.softAPmacAddress();
    mac.replace(":", ""); 

    String apSSID = "Caller_" + mac;
    WiFi.softAP(apSSID.c_str(), "12345678");

    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP IP address: ");
    Serial.println(IP); 
   
    // Routes for serving web pages and resources in AP mode
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->send(LittleFS, "/index.html", "text/html");
    });
    
    server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
      request->send(LittleFS, "/style.css", "text/css");
    });

    server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->send(LittleFS, "/script.js", "application/javascript");
    });

    // Handle configuration settings via POST request in AP mode
    server.on("/submit", HTTP_POST, [](AsyncWebServerRequest *request) {
      int params = request->params();
      for(int i=0;i<params;i++){
        const AsyncWebParameter* p = request->getParam(i);
        if(p->isPost()){
          if (p->name() == SSID_INPUT) {
            ssid = p->value().c_str();
            Serial.print("SSID set to: ");
            Serial.println(ssid);
            writeFile(LittleFS, ssidPath, ssid.c_str());
          }
          if (p->name() == IP_INPUT) {
            ip = p->value().c_str();
            Serial.print("IP Address set to: ");
            Serial.println(ip);
            writeFile(LittleFS, ipPath, ip.c_str());
          }
          if (p->name() == GATEWAY_INPUT) {
            gateway = p->value().c_str();
            Serial.print("Gateway set to: ");
            Serial.println(gateway);
            writeFile(LittleFS, gatewayPath, gateway.c_str());
          }
          if (p->name() == PASS_INPUT) {
            pass = p->value().c_str();
            Serial.print("Password set to: ");
            Serial.println(pass);
            writeFile(LittleFS, passPath, pass.c_str());
          }
          if (p->name() == PASS2_INPUT) {
            // Empty
          }
        }
      }
      request->send(200, "text/plain", "Done. Device will restart, connect to your router and go to IP address: " + ip);
      delay(3000);
      ESP.restart();      // Restart the device to apply new settings
    });
    server.begin();
    ElegantOTA.begin(&server);
  }
}

void loop() {

  // Check if WiFi setup was successful
  if(wifiSetup) {
      // Handle Button 1 press event
      if (button1Pressed != previousButton1State) {
        previousButton1State = button1Pressed;
        if (button1Pressed) {
          digitalWrite(ledPin1, HIGH);
          if (Enablebtn1){
            if (EnableSingleMode) {
              // Read JSON data from LittleFS
              json1 = readFile(LittleFS, jsonAPI1);
              Serial.println("SingleMode Button1");
              JSONVar jsonObj1 = JSON.parse(json1);
              // Append device-specific information to request code
              if (JSON.typeof(jsonObj1["reqCode"]) == "undefined") {
                Serial.println("reqCode is not defined");
              }
              else {
                String baseReqCode = (const char*) jsonObj1["reqCode"];
                jsonObj1["reqCode"] = baseReqCode + String(deviceName_var) + String(counter1);
              }
              // Convert JSON object back to string
              String jsonString1 = JSON.stringify(jsonObj1);
              // Send JSON data over sendJsonData function
              sendJsonData(jsonString1);
              counter1++;
            }
          }
          state1 = 1;
        } else {
          digitalWrite(ledPin1, LOW);
          state1 = 0;
        }
        // Send updated information to all WebSocket clients
        ws.textAll(getInfor());
      }
      // Handle Button 2 press event
      else if (button2Pressed != previousButton2State) {
        previousButton2State = button2Pressed;
        if (button2Pressed) {
          digitalWrite(ledPin2, HIGH);
          if (Enablebtn2){
            if (EnableSingleMode) {
              // Read JSON data from LittleFS
              json2 = readFile(LittleFS, jsonAPI2);
              Serial.println("SingleMode Button2");
              JSONVar jsonObj2 = JSON.parse(json2);
              // Append device-specific information to request code
              if (JSON.typeof(jsonObj2["reqCode"]) == "undefined") {
                Serial.println("reqCode is not defined");
              }
              else {
                String baseReqCode = (const char*) jsonObj2["reqCode"];
                jsonObj2["reqCode"] = baseReqCode + String(deviceName_var) + String(counter2);
              }
              // Convert JSON object back to string
              String jsonString2 = JSON.stringify(jsonObj2);
              // Send JSON data over sendJsonData function
              sendJsonData(jsonString2);
              counter2++;
            }
          }
          state2 = 1;
        } else {
          digitalWrite(ledPin2, LOW);
          state2 = 0;
        }
        // Send updated information to all WebSocket clients
        ws.textAll(getInfor());
      }
  }
  // If WiFi setup failed, toggle LEDs every second
  else {
    unsigned long currentMillis = millis();
    if (currentMillis - previousToggleMillis >= 1000) {
      ledToggleState = !ledToggleState;
      digitalWrite(ledPin1, ledToggleState);
      digitalWrite(ledPin2, ledToggleState);
      previousToggleMillis = currentMillis;
    }
  }

  // Clean up WebSocket clients
  ws.cleanupClients();
}

// Blinks LEDs for one period (one_p) in a cycle of 6 blinks
void one_period() {
  int loop_count = 0;
  unsigned long previousMillis1 = 0;
  int led_state = LOW;

  while (loop_count < 6) {
    unsigned long currentTime1 = millis();
    if (currentTime1 - previousMillis1 >= one_p) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = currentTime1;
      loop_count++;
    }
  }

  // Ensure LEDs are off after completing the cycle
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}

// Blinks LEDs for half period (half_p) in a cycle of 6 blinks
void half_period() {
  int loop_count = 0;
  unsigned long previousMillis1 = 0;
  int led_state = LOW;
  while (loop_count < 6) {
    unsigned long currentTime1 = millis();
    if (currentTime1 - previousMillis1 >= half_p) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = currentTime1;
      loop_count++;
    }
  }

  // Ensure LEDs are off after completing the cycle
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
}

// Blinks LEDs for half period (half_p) in a cycle of 10 blinks
void half_period_v2() {
  int loop_count = 0;
  unsigned long previousMillis1 = 0;
  int led_state = LOW;
  while (loop_count < 10) {
    unsigned long currentTime1 = millis();
    if (currentTime1 - previousMillis1 >= half_p) {
      led_state = !led_state;
      digitalWrite(ledPin1, led_state);
      digitalWrite(ledPin2, led_state);
      previousMillis1 = currentTime1;
      loop_count++;
    }
  }
  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
  ElegantOTA.loop();

}

// Sends JSON data to the server
void sendJsonData(String Stringjson) {
    HTTPClient http;
    if(!http.begin(serverName)){
      Serial.println("Failed to start HTTP connection");
      Serial.print("ServerName: ");
      Serial.println(serverName);
      return;
    }
    http.addHeader("Content-Type", "application/json");

    Serial.println(Stringjson);
    int httpResponseCode = http.POST(Stringjson);
    
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println(httpResponseCode);
      Serial.println(response);
      if (httpResponseCode == 201){
        one_period();
      }
      else{
        half_period_v2();
      }
    } else {
      Serial.print("Error on sending POST: ");
      Serial.println(httpResponseCode);
    }
    http.end();
}