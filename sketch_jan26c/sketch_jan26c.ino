#include "LittleFS.h"

void setup() {
  Serial.begin(115200);
  LittleFS.begin(true); // true = format nếu lỗi
  delay(3000);
}
void loop() {}