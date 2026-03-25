#include <Streaming.h>
#include "GravityTDS.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <Chrono.h>
#include <avr/wdt.h>
#include <Bounce2.h>

#define RELAY_EXTRA1_PIN 3
#define RED_LED_PIN 4
#define GREEN_LED_PIN 5
#define RELAY_EXTRA2_PIN 6
#define SIM_TX_PIN 7
#define SIM_RX_PIN 8
#define SELONOID_VALVE_PIN 9
#define PUMP1_PIN 10
#define PUMP2_PIN 11
#define BUTTON_PIN 12
#define PH_SENSOR_PIN A2
#define TDS_PIN A3
#define ECHO_PIN A0

#define TRIG_PIN A1

#define readingDelay 1000

#define maxPHLevel 8.5
#define maxTDS 1000
#define minPHLevel 6.5
#define minTDS 0

GravityTDS gravityTds;
LiquidCrystal_I2C lcd(0x27, 20, 4);
SoftwareSerial mySim800(SIM_TX_PIN, SIM_RX_PIN);

bool isSystemOff = true;

Chrono sensorChrono;
Chrono myChrono;
Chrono displayChrono;

int mode;
int buttonMode;
int displayMode;

bool sent;
String number;

bool inLow;

float phValue;
float phValue1;
float phValue2;
float phValue3;
float phValue4;
float phValue5;
float phValue6;
float phValue7;
float phValue8;
float phValue9;
float phValue10;

float tdsValue;
int waterLevelValue;

Bounce debouncer = Bounce();
void setup() {
  wdt_disable();
  Serial.begin(9600);
  Serial.setTimeout(100);

  mySim800.begin(9600);
  mySim800.setTimeout(100);

  Serial << "BEGIN" << endl;
  pinMode(RELAY_EXTRA1_PIN, OUTPUT);
  pinMode(RELAY_EXTRA2_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(SELONOID_VALVE_PIN, OUTPUT);
  pinMode(PUMP1_PIN, OUTPUT);
  pinMode(PUMP2_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(PH_SENSOR_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  debouncer.attach(BUTTON_PIN);
  debouncer.interval(50);
  allOff();
  gravityTds.setPin(TDS_PIN);
  gravityTds.setAref(5.0);       //reference voltage on ADC, default 5.0V on Arduino UNO
  gravityTds.setAdcRange(1024);  //1024 for 10bit ADC;4096 for 12bit ADC
  gravityTds.begin();

  Serial.begin(9600);
  Serial.setTimeout(100);

  // findI2cAddress();
  lcd.begin();
  lcd.backlight();
  lcd.setCursor(0, 0), lcd << F("====================");
  lcd.setCursor(0, 1), lcd << F("       ARSENIC      ");
  lcd.setCursor(0, 2), lcd << F("     FILTERATION    ");
  lcd.setCursor(0, 3), lcd << F("====================");
  delay(5000);
  myChrono.restart();
  // RecieveMessage();
  wdt_enable(WDTO_8S);
}

void loop() {
  normalProcess();
  wdt_reset();
}

void GSMParser() {
  if (mySim800.available()) {
    String receivedMessage = mySim800.readString();
    receivedMessage.trim();
    String phoneNumber, emptyField, date, time, message;
    Serial << "receivedMessage  ::" << receivedMessage << endl;
    if (receivedMessage.startsWith("+CMT:")) {
      int firstQuote = receivedMessage.indexOf('\"');
      int secondQuote = receivedMessage.indexOf('\"', firstQuote + 1);
      phoneNumber = receivedMessage.substring(firstQuote + 1, secondQuote);

      int thirdQuote = receivedMessage.indexOf('\"', secondQuote + 1);
      int fourthQuote = receivedMessage.indexOf('\"', thirdQuote + 1);

      int commaIndex = receivedMessage.indexOf(',', fourthQuote + 3);
      int newlineIndex = receivedMessage.indexOf('\n');
      Serial << "firstQuote :: " << firstQuote << "\t\tsecondQuote :: " << secondQuote << "\t\tthirdQuote :: " << thirdQuote << "\t\tfourthQuote :: " << fourthQuote + 3 << "\t\tComma Index :: " << commaIndex << endl;

      date = receivedMessage.substring(fourthQuote + 3, commaIndex);
      time = receivedMessage.substring(commaIndex + 1, newlineIndex);


      message = receivedMessage.substring(newlineIndex + 1);
      Serial << "phoneNumber :: " << phoneNumber << "\t\tdate :: " << date << "\t\ttime :: " << time << "\t\tmessage :: " << message << endl;
      if (message == "*REGISTER#") {
        Serial << "REGISTER" << endl;
        savePhoneNumber(10, phoneNumber.c_str());
        delay(1000);
        sendSMS(phoneNumber, "Successfully registered!");
        number = phoneNumber;
      }
    } else if (receivedMessage.startsWith("AT+CPBR=10,10")) {
      int newlineIndex = receivedMessage.indexOf('\n');
      message = receivedMessage.substring(newlineIndex + 1);
      Serial << "Message :: " << message << endl;
      if (message.startsWith("+CPBR: 10,")) {
        int firstQuote = receivedMessage.indexOf('\"');
        int secondQuote = receivedMessage.indexOf('\"', firstQuote + 1);
        phoneNumber = receivedMessage.substring(firstQuote + 1, secondQuote);
        Serial << "Phone Number :: " << phoneNumber << endl;
        number = phoneNumber;
        if (mode == 1) {
          mode = 2;
        }
      } else {
        if (mode == 1) {
          mode = -1;
        }
      }
    } else if (receivedMessage.startsWith("AT+CPIN?") && receivedMessage.indexOf("READY") != -1) {
      Serial << "GSM OK" << endl;

      if (mode == 0) {
        delay(2000);
        RecieveMessage();
        mode = 1;
      }
    }
  }
}

void normalProcess() {
  GSMParser();
  switch (mode) {
    case -1:
      lcd.setCursor(0, 0), lcd << F("====================");
      lcd.setCursor(0, 1), lcd << F("    NO NUMBER       ");
      lcd.setCursor(0, 2), lcd << F("    REGISTERED      ");
      lcd.setCursor(0, 3), lcd << F("====================");

      break;
    case 0:
      lcd.setCursor(0, 0), lcd << F("====================");
      lcd.setCursor(0, 1), lcd << F("    INITIALIZING    ");
      lcd.setCursor(0, 2), lcd << F("                    ");
      lcd.setCursor(0, 3), lcd << F("====================");
      if (myChrono.hasPassed(readingDelay)) {
        myChrono.restart();
        checkGSM();
      }
      break;
    case 1:
      lcd.setCursor(0, 0), lcd << F("====================");
      lcd.setCursor(0, 1), lcd << F("   RETRIEVE NUMBER  ");
      lcd.setCursor(0, 2), lcd << F("      FROM SIM      ");
      lcd.setCursor(0, 3), lcd << F("====================");
      if (myChrono.hasPassed(readingDelay * 4)) {
        myChrono.restart();
        retrievePhoneNumbers();
      }
      break;
    case 2:
      switch (buttonMode) {
        case 0:
          if (isButtonPressed()) {
            buttonMode = 1;
          }
          break;

        case 1:
          if (!isButtonPressed()) {
            isSystemOff = !isSystemOff;
            buttonMode = 0;
            if (!isSystemOff) {
              Serial << "FIRST READING" << endl;
              getWaterLevel();
              getTDS();
              for (int i = 0; i < 10; ++i) {
                getPHLevel();
              }


              delay(1000);
            }
          }
          break;
      }

      if (isSystemOff) {
        greenOff();
        redOn();
        pump1Off();
        pump2Off();
        valveOff();
        lcd.setCursor(0, 0), lcd << F("====================");
        lcd.setCursor(0, 1), lcd << F("       SYSTEM       ");
        lcd.setCursor(0, 2), lcd << F("        OFF         ");
        lcd.setCursor(0, 3), lcd << F("====================");
      } else {
        if (displayChrono.hasPassed(2000)) {
          displayChrono.restart();
          displayMode++;
          if (displayMode > 2) {
            displayMode = 0;
          }
          if (displayMode == 0) {
            lcd.setCursor(0, 0), lcd << F("====================");
            lcd.setCursor(0, 1), lcd << F("     Water Level    ");
            lcd.setCursor(0, 2), lcd << F("     ") << waterLevelValue << "%    ";
            lcd.setCursor(0, 3), lcd << F("====================");
          } else if (displayMode == 1) {
            lcd.setCursor(0, 0), lcd << F("====================");
            lcd.setCursor(0, 1), lcd << F("      PH LEVEL      ");
            if (phValue > minPHLevel && phValue < maxPHLevel) {
              lcd.setCursor(0, 2), lcd << F("      NORMAL        ");
            } else {
              lcd.setCursor(0, 2), lcd << F("     NOT SAFE       ");
            }
            lcd.setCursor(0, 3), lcd << F("====================");
          } else if (displayMode == 2) {
            lcd.setCursor(0, 0), lcd << F("====================");
            lcd.setCursor(0, 1), lcd << F("      TDS LEVEL     ");
            if (tdsValue > minTDS && tdsValue < maxTDS) {
              lcd.setCursor(0, 2), lcd << F("      NORMAL        ");
            } else {
              lcd.setCursor(0, 2), lcd << F("     NOT SAFE       ");
            }
            lcd.setCursor(0, 3), lcd << F("====================");
          }
        }
        greenOn();
        if (waterLevelValue > 90) {
          mode = 3;
          pump1Off();
          pump2Off();
          valveOff();
          sendSMS(number, "PH Level and TDS is LOW");
        } else if (waterLevelValue > 10) {
          if (sensorChrono.hasPassed(readingDelay)) {
            sensorChrono.restart();
            getWaterLevel();
            getTDS();
            getPHLevel();

            if (phValue > maxPHLevel || tdsValue > maxTDS) {
              Serial << "READING HIGH" << endl;
              redOn();
              if (!sent) {
                sendSMS(number, "PH Level and TDS is HIGH");
                sent = true;
              }
              pump1Off();
              pump2Off();
              valveOff();

            } else if (phValue < minPHLevel || tdsValue < minTDS) {
              Serial << "READING LOW" << endl;
              redOn();
              if (!sent) {
                sendSMS(number, "PH Level and TDS is LOW");
                sent = true;
              }
            } else {
              valveOn();
              pump1On();
              pump2On();
              redOff();
              sent = false;
            }
          }
        } else {
          pump1Off();
          pump2Off();
          valveOff();
        }
      }
      break;
    case 3:
      getWaterLevel();
      if (waterLevelValue < 10) {
        mode = 2;
      }
      break;
  }
}

void testing() {
  if (Serial.available()) {
    String reading = Serial.readString();
    Serial << reading << endl;

    reading.trim();
    if (reading == "0") {
      Serial << "All OFF" << endl;
      allOff();
    } else if (reading == "1") {
      Serial << "Red On" << endl;
      redOn();
    } else if (reading == "2") {
      Serial << "Green On" << endl;
      greenOn();
    } else if (reading == "a") {
      Serial << "All Pump Off" << endl;
      pump1Off();
      pump2Off();
      valveOff();
    } else if (reading == "s") {
      Serial << "All Pump On" << endl;
      valveOn();
      pump1On();
      pump2On();
    } else if (reading == "q") {
      Serial << "Valve On" << endl;
      valveOn();
    } else if (reading == "w") {
      Serial << "Pump 1 On" << endl;
      pump1On();
    } else if (reading == "e") {
      Serial << "Pump 2 On" << endl;
      pump2On();
    } else if (reading == "z") {
      Serial << "Water Level" << endl;
      getWaterLevel();
    } else if (reading == "x") {
      Serial << "SMS Send" << endl;
      sendSMS("+639760337858", "Hello");
    } else if (reading == "c") {
      Serial << "Save phone number" << endl;
      savePhoneNumber(10, "+639760337858");
    } else if (reading == "v") {
      Serial << "Retrive Phone Number" << endl;
      retrievePhoneNumbers();
    } else if (reading == "b") {
      Serial << "Recieve message" << endl;
      RecieveMessage();
    } else if (reading == "n") {
      Serial << "Check GSM" << endl;
      checkGSM();
    } else if (reading == "o") {
      Serial << "LOW" << endl;
      inLow = true;
    } else if (reading == "p") {
      Serial << "HIGH" << endl;
      inLow = false;
    }
  }
}
void allOff() {
  redOff();
  greenOff();
  valveOff();
  pump1Off();
  pump2Off();
  relay1Off();
  relay2Off();
}


int getWaterLevel() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  int x = pulseIn(ECHO_PIN, HIGH) * 0.034 / 2;
  x = constrain(map(x, 56, 5, 0, 100), 0, 100);
  waterLevelValue = x;
}

void checkGSM() {
  mySim800 << "AT+CPIN?" << endl;
}

void RecieveMessage() {
  Serial << "RecieveMessage" << endl;
  mySim800 << "AT+CNMI=2,2,0,0,0" << endl;
}


void sendSMS(String phoneNumber, String message) {
  mySim800 << "AT+CMGF=1" << endl;  //sms mode to text
  delay(100);
  mySim800 << "AT+CMGS=\"" << phoneNumber << "\"" << endl;
  delay(100);
  mySim800 << message << endl;
  delay(100);
  mySim800 << (char)26 << endl;
  delay(100);
  mySim800 << endl;
}

void savePhoneNumber(int index, const char* phoneNumber) {
  mySim800 << "AT+CPBW=" << index << ",\"" << phoneNumber << "\"" << endl;
}

void retrievePhoneNumbers() {
  mySim800 << "AT+CPBR=10,10" << endl;
}

void getTDS() {
  gravityTds.setTemperature(25);  // set the temperature and execute temperature compensation
  gravityTds.update();            //sample and calculate
  tdsValue = gravityTds.getTdsValue();
}

void getPHLevel() {
  phValue10 = phValue9;
  phValue9 = phValue8;
  phValue8 = phValue7;
  phValue7 = phValue6;
  phValue6 = phValue5;
  phValue5 = phValue4;
  phValue4 = phValue3;
  phValue3 = phValue2;
  phValue2 = phValue1;
  phValue1 = constrain(mapfloat(analogRead(PH_SENSOR_PIN), 0, 1023, 14, 0), 0, 14);
  phValue = (phValue1 + phValue2 + phValue3 + phValue4 + phValue5 + phValue6 + phValue7 + phValue8 + phValue9 + phValue10) / 10;
}

float mapfloat(long x, long in_min, long in_max, long out_min, long out_max) {
  return (float)(x - in_min) * (out_max - out_min) / (float)(in_max - in_min) + out_min;
}

void redOn() {
  digitalWrite(RED_LED_PIN, LOW);
}

void redOff() {
  digitalWrite(RED_LED_PIN, HIGH);
}

void greenOn() {
  digitalWrite(GREEN_LED_PIN, LOW);
}

void greenOff() {
  digitalWrite(GREEN_LED_PIN, HIGH);
}

void valveOn() {
  if (!digitalRead(SELONOID_VALVE_PIN)) {
    digitalWrite(SELONOID_VALVE_PIN, HIGH);
    delay(2000);
  }
}

void valveOff() {
  if (digitalRead(SELONOID_VALVE_PIN)) {
    delay(2000);
    digitalWrite(SELONOID_VALVE_PIN, LOW);
  }
}


void pump1On() {
  digitalWrite(PUMP1_PIN, HIGH);
}

void pump1Off() {
  digitalWrite(PUMP1_PIN, LOW);
}

void pump2On() {
  digitalWrite(PUMP2_PIN, HIGH);
}

void pump2Off() {
  digitalWrite(PUMP2_PIN, LOW);
}


void relay1Off() {
  digitalWrite(RELAY_EXTRA1_PIN, HIGH);
}

void relay2Off() {
  digitalWrite(RELAY_EXTRA2_PIN, HIGH);
}

bool isButtonPressed() {
  debouncer.update();
  return debouncer.fell();
}
void findI2cAddress() {
  byte error, address;
  int nDevices;

  Serial.println("Scanning...");

  nDevices = 0;
  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address < 16)
        Serial.print("0");

      Serial.print(address, HEX);
      Serial.println("  !");

      nDevices++;
    } else if (error == 4) {
      Serial.print("Unknown error at address 0x");
      if (address < 16)
        Serial.print("0");

      Serial.println(address, HEX);
    }
  }

  if (nDevices == 0)
    Serial.println("No I2C devices found");
  else
    Serial.println("done");
  while (true)
    ;
}