#define PIN_BTN1 26
#define PIN_BTN2 27
#define PIN_LED1 16
#define PIN_LED2 13

int btn1State = 0;
int btn2State = 0;

void setup() { 
  pinMode(PIN_BTN1, INPUT_PULLUP); 
  pinMode(PIN_BTN2, INPUT_PULLUP); 
  pinMode(PIN_LED1, OUTPUT); 
  pinMode(13, OUTPUT); 
  // digitalWrite(PIN_LED1, LOW); 
  // digitalWrite(PIN_LED2, LOW); 
  Serial.begin(115200);
  } 
void loop() { 
  if (btn2State != digitalRead(PIN_BTN2)){
    if (digitalRead(PIN_BTN2) == 0){
      delay(50);
      if (digitalRead(PIN_BTN2) == 0){
        Serial.println("nut nhan 2 duoc nhan");
        btn2State = digitalRead(PIN_BTN2);
        digitalWrite(13, HIGH);
      }
    }
    else {
      delay(20);
      if (digitalRead(PIN_BTN2) == 1){
        Serial.println("nut nhan 2 duoc khong duoc nhan");
        btn2State = digitalRead(PIN_BTN2);
        digitalWrite(13, LOW);
      }
      
    }
  }
  if (btn1State != digitalRead(PIN_BTN1)){
    if (digitalRead(PIN_BTN1) == 0){
      delay(50);
      if (digitalRead(PIN_BTN1) == 0){
        Serial.println("nut nhan 1 duoc nhan");
        btn1State = digitalRead(PIN_BTN1);
        digitalWrite(PIN_LED1, HIGH);
      }
    }
    else {
      delay(20);
      if (digitalRead(PIN_BTN1) == 1){
        Serial.println("nut nhan 1 duoc khong duoc nhan");
        btn1State = digitalRead(PIN_BTN1);
        digitalWrite(PIN_LED1, LOW);
      }
      
    }
  }
  // btn2State = digitalRead(PIN_BTN2);
  // if (digitalRead(PIN_BTN1) == LOW) 
  // { 
  //   digitalWrite(PIN_LED1, HIGH); 
  // } 
  // else 
  // {
  //   digitalWrite(PIN_LED1, LOW); 
  // } 
  // if (digitalRead(PIN_BTN2) == LOW) 
  // { 
  //   digitalWrite(PIN_LED2, HIGH); 
  // } 
  // else 
  // { 
  //   digitalWrite(PIN_LED2, LOW); 
  // } 
}