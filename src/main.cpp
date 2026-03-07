#define BLYNK_TEMPLATE_ID "TMPL395bqK0MY"
#define BLYNK_TEMPLATE_NAME "rfid medicine dispenser"
#define BLYNK_AUTH_TOKEN "pSASo3Ikgwl-v9qE0tRvsWMwSB0I_PZy"

#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <RTClib.h>
#include <ESP32Servo.h>

// WiFi credentials
char ssid[] = "GUNGUN";
char pass[] = "gungun1234";

// RFID pins
#define SS_PIN 5
#define RST_PIN 13

// LEDs and buzzer
#define RED_LED 2
#define GREEN_LED 4
#define BUZZER 32

// Servo pins
#define SERVO1_PIN 25
#define SERVO2_PIN 26
#define SERVO3_PIN 27

MFRC522 rfid(SS_PIN, RST_PIN);
RTC_DS3231 rtc;

Servo servoTop;
Servo servoBottom;
Servo servoPush;

// Alarm time from Blynk (default 0:0, updated by app)
int alarmHour = 0;
int alarmMinute = 0;

// Dose counter
int doseCount = 0;
int totalDose = 30;

// Alarm states
bool alarmActive = false;
bool dispensingDone = false;

// RFID allowed UID
byte allowedUID[4] = {0x69, 0xA2, 0xC7, 0x01};

// Forward declarations
bool checkCard();
void dispenseMedicine();

// Sync alarm time from Blynk when ESP32 connects/reconnects
BLYNK_CONNECTED()
{
  Serial.println(">>> Blynk connected! Syncing V1...");
  Blynk.syncVirtual(V1); // Sync alarm time from Time Scheduler
}

// Blynk Time Scheduler on V1 - receives seconds since midnight
BLYNK_WRITE(V1)
{
  Serial.println(">>> V1 callback fired! (Time Scheduler)");

  int seconds = param.asInt();
  Serial.printf("V1 raw value (seconds): %d\n", seconds);

  alarmHour = seconds / 3600;
  alarmMinute = (seconds % 3600) / 60;

  Serial.printf("Alarm Time Set: %02d:%02d\n", alarmHour, alarmMinute);
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== RFID Medicine Dispenser Starting ===");

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(BUZZER, LOW);

  Wire.begin();
  SPI.begin();

  rfid.PCD_Init();

  if (!rtc.begin())
  {
    Serial.println("RTC not detected");
    while (1);
  }

  // Set RTC to compile time if it lost power
  if (rtc.lostPower())
  {
    Serial.println("RTC lost power, setting time to compile time!");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  DateTime now = rtc.now();
  Serial.printf("RTC Time: %02d:%02d:%02d\n", now.hour(), now.minute(), now.second());

  // Connect to Blynk (this also handles WiFi connection)
  Serial.println("Connecting to Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Blynk Ready!");

  // Send initial dose count to dashboard gauge (V2)
  Blynk.virtualWrite(V2, doseCount);

  // Attach servos
  servoTop.attach(SERVO1_PIN);
  servoBottom.attach(SERVO2_PIN);
  servoPush.attach(SERVO3_PIN);

  servoTop.write(0);
  servoBottom.write(0);
  servoPush.write(0);

  Serial.println("=== System Ready ===");
}

void loop()
{
  Blynk.run();

  DateTime now = rtc.now();

  // Print time every 5 seconds
  static unsigned long lastPrint = 0;

  if (millis() - lastPrint > 5000)
  {
    Serial.printf("RTC Time: %02d:%02d:%02d | Alarm: %02d:%02d | Active: %d | Done: %d\n",
                  now.hour(), now.minute(), now.second(),
                  alarmHour, alarmMinute, alarmActive, dispensingDone);
    lastPrint = millis();
  }

  // Check alarm time
  if (!alarmActive && !dispensingDone)
  {
    if (now.hour() == alarmHour && now.minute() == alarmMinute)
    {
      alarmActive = true;
      Serial.println(">>> Medicine Time! Alarm ACTIVATED!");
    }
  }

  // Alarm behaviour
  if (alarmActive)
  {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER, HIGH);

    // Wait for RFID scan
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial())
    {
      if (checkCard())
      {
        Serial.println("Correct Card");

        digitalWrite(BUZZER, LOW);
        digitalWrite(RED_LED, LOW);
        digitalWrite(GREEN_LED, HIGH);

        dispenseMedicine();

        digitalWrite(GREEN_LED, LOW);

        doseCount++;

        Blynk.virtualWrite(V2, doseCount);  // Send dose count to V2 gauge

        alarmActive = false;
        dispensingDone = true;
      }

      else
      {
        Serial.println("Wrong Card");

        for (int i = 0; i < 3; i++)
        {
          digitalWrite(BUZZER, HIGH);
          delay(200);
          digitalWrite(BUZZER, LOW);
          delay(200);
        }
      }

      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();
    }
  }

  if (now.minute() != alarmMinute)
  {
    dispensingDone = false;
  }

  delay(200);
}

// Check RFID UID
bool checkCard()
{
  for (byte i = 0; i < 4; i++)
  {
    if (rfid.uid.uidByte[i] != allowedUID[i])
    {
      return false;
    }
  }
  return true;
}

// Medicine dispensing mechanism
void dispenseMedicine()
{
  Serial.println("Dispensing Medicine");

  servoTop.write(60);
  delay(1000);

  servoTop.write(120);
  delay(1000);

  servoBottom.write(90);
  delay(1000);

  servoPush.write(90);
  delay(1000);

  servoPush.write(0);

  servoTop.write(0);
  servoBottom.write(0);

  Serial.println("Dispensing Done");
}