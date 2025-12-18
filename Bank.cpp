#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SDA_PIN 10
#define RST_PIN 5
#define BUZZER 6
#define RELAY 7

MFRC522 rfid(SDA_PIN, RST_PIN);
Servo doorServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// AUTHORIZED CARD UID (example)
byte authorizedUID[4] = {0x12, 0x34, 0x56, 0x78};

int unauthorizedCount = 0;
unsigned long lastScanTime = 0;

// -------- ML DATA --------
// Features:
// 1) UID match (0 or 1)
// 2) Time gap between scans
// 3) Unauthorized count

bool mlPredict(bool uidMatch, unsigned long timeGap, int unauthCount) {
  // VERY SIMPLE ML CLASSIFIER (kNN-like rule)
  if (uidMatch) return true;

  if (unauthCount >= 2 && timeGap < 5000) {
    return false; // anomaly detected
  }

  return true;
}

bool compareUID(byte *uid) {
  for (byte i = 0; i < 4; i++) {
    if (uid[i] != authorizedUID[i]) return false;
  }
  return true;
}

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  doorServo.attach(9);
  doorServo.write(0);

  pinMode(BUZZER, OUTPUT);
  pinMode(RELAY, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Vault System");
  delay(2000);
  lcd.clear();
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  unsigned long currentTime = millis();
  unsigned long timeGap = currentTime - lastScanTime;
  lastScanTime = currentTime;

  bool uidMatch = compareUID(rfid.uid.uidByte);
  bool access = mlPredict(uidMatch, timeGap, unauthorizedCount);

  lcd.clear();

  if (access && uidMatch) {
    unauthorizedCount = 0;
    lcd.print("Access Granted");
    doorServo.write(90);
    delay(3000);
    doorServo.write(0);
  }
  else {
    unauthorizedCount++;
    lcd.print("Access Denied");

    if (unauthorizedCount >= 2) {
      lcd.setCursor(0,1);
      lcd.print("Vault Flooding");

      digitalWrite(BUZZER, HIGH);
      digitalWrite(RELAY, HIGH); // pump ON
      delay(5000);

      digitalWrite(BUZZER, LOW);
      digitalWrite(RELAY, LOW);
    }
  }

  rfid.PICC_HaltA();
}