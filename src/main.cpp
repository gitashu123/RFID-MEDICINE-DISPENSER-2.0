/**
 * @file main2.cpp
 * @brief Main firmware for the Automatic RFID-Based Smart Medicine Dispenser
 * 
 * Hardware: ESP32
 * Components:
 *  - MFRC522 (RFID)
 *  - DS3231 (RTC)
 *  - 3x Servo Motors
 *  - HC-SR04 (Ultrasonic)
 *  - Buzzer
 *  - 2x LEDs (Red, Green)
 */

// Blynk template info (MUST be before #include <BlynkSimpleEsp32.h>)
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <RTClib.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Blynk credentials
char auth[] = "YOUR_BLYNK_TOKEN";
char ssid[] = "Radhekrishna";
char pass[] = "12345678";

// --- PIN DEFINITIONS (CORRECTED & CONFLICT-FREE) ---

// RFID (MFRC522)
#define SS_PIN   5    // RFID SDA  -> GPIO 5
#define RST_PIN  13   // RFID RST  -> GPIO 13

// LEDs & Buzzer
#define RED_LED   2   // Red LED   -> GPIO 2
#define GREEN_LED 4   // Green LED -> GPIO 4
#define BUZZER    32  // Buzzer    -> GPIO 32

// Servos
#define SERVO1_PIN 25 // Top Servo: Medicine Selection
#define SERVO2_PIN 26 // Bottom Servo: Dose Control
#define SERVO3_PIN 27 // Push Servo: Medicine Output

// Ultrasonic (HC-SR04) - NOT CONNECTED YET, define pins when ready
// #define TRIG_PIN 33
// #define ECHO_PIN 34

// --- GLOBAL OBJECTS ---
MFRC522 rfid(SS_PIN, RST_PIN);
RTC_DS3231 rtc;
Servo servoTop;
Servo servoBottom;
Servo servoPush;

// --- SYSTEM VARIABLES ---

// Schedule Variables (In a real app, these come from Firebase/API)
int alarmHour = 00;
int alarmMinute =03;
int medicineType = 1; // 1=A, 2=B, 3=C
int numTablets = 2;   // Dosage

bool isAlarmActive = false;
bool dispensingDone = false;

// Your card UID (scanned: 69 A2 C7 01)
byte allowedUID[4] = {0x69, 0xA2, 0xC7, 0x01};

// Non-blocking buzzer variables
unsigned long lastBuzzTime = 0;
bool buzzerState = false;
const int buzzInterval = 300; // ms between beeps

// Function Prototypes
void handleDispensing();
bool checkCard();

// --- SETUP ---
void setup() {
  Serial.begin(115200);

  // Initialize Pins
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(BUZZER, LOW);

  // Initialize I2C & SPI
  Wire.begin();
  SPI.begin();

  // Initialize RFID
  rfid.PCD_Init();
  delay(500);

  // Verify RFID module
  byte version = rfid.PCD_ReadRegister(rfid.VersionReg);
  Serial.print("MFRC522 Firmware: 0x");
  Serial.println(version, HEX);
  if (version == 0x00 || version == 0xFF) {
    Serial.println("ERROR: MFRC522 not detected! Check wiring.");
    while (true) { delay(1000); }
  }

  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("ERROR: RTC not found! Check wiring.");
    while (1);
  }

  // NOTE: Uncomment this LINE ONCE to set the time, then re-upload with it commented out!
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  // Print current RTC time at startup
  DateTime now = rtc.now();
  Serial.printf("Current RTC Time: %02d/%02d/%04d %02d:%02d:%02d\n",
                now.day(), now.month(), now.year(),
                now.hour(), now.minute(), now.second());


  // Connect to Wi-Fi (non-blocking so system works even without WiFi)
  WiFi.begin(ssid, pass);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Blynk.config(auth);       // Configure Blynk (non-blocking)
    Blynk.connect(5000);      // Try to connect, 5 second timeout
  } else {
    Serial.println("\nWiFi Failed - Running in Offline Mode");
  }

  // Initialize Servos AFTER WiFi to avoid ESP32 LEDC channel conflicts
  servoTop.attach(SERVO1_PIN);
  servoBottom.attach(SERVO2_PIN);
  servoPush.attach(SERVO3_PIN);

  // Reset Servos to home positions
  servoTop.write(0);
  servoBottom.write(0);
  servoPush.write(0);
  delay(500);

  // Quick servo test at startup (small sweep to verify wiring)
  Serial.println("Testing servos...");
  servoTop.write(30);    delay(400);
  servoTop.write(0);     delay(400);
  servoBottom.write(30); delay(400);
  servoBottom.write(0);  delay(400);
  servoPush.write(30);   delay(400);
  servoPush.write(0);    delay(400);
  Serial.println("Servo test done.");

  Serial.printf("Alarm set for %02d:%02d\n", alarmHour, alarmMinute);
  Serial.println("System Ready - Waiting for Scheduled Time...");
}

// --- MAIN LOOP ---
void loop() {

  if (Blynk.connected()) {
    Blynk.run();
  }

  DateTime now = rtc.now();

  // Every 5 seconds, print the time (optional, for debugging)
  static unsigned long lastTimePrint = 0;
  if (millis() - lastTimePrint > 5000) {
    Serial.printf("Time: %02d:%02d:%02d\n", now.hour(), now.minute(), now.second());
    lastTimePrint = millis();
  }

  // 1. Check Schedule
  if (!isAlarmActive && !dispensingDone) {
    if (now.hour() == alarmHour && now.minute() == alarmMinute) {
      isAlarmActive = true;
      Serial.println("ALARM! It's time for medicine.");
    }
  }

  // 2. Alarm State Handling (Non-blocking buzzer)
  if (isAlarmActive) {
    digitalWrite(RED_LED, HIGH);

    if (millis() - lastBuzzTime >= buzzInterval) {
      buzzerState = !buzzerState;
      digitalWrite(BUZZER, buzzerState ? HIGH : LOW);
      lastBuzzTime = millis();
    }

    // 3. Wait for RFID Scan
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      Serial.println("Card Detected! Verifying...");
      
      if (checkCard()) {
        Serial.println(">> Correct Card - Dispensing medicine");

        // Stop the alarm
        isAlarmActive = false;
        digitalWrite(RED_LED, LOW);
        digitalWrite(BUZZER, LOW);
        buzzerState = false;
        
        // Feedback: Green light
        digitalWrite(GREEN_LED, HIGH);

        // 4. Start Dispensing Process
        handleDispensing();
        
        digitalWrite(GREEN_LED, LOW);
        dispensingDone = true; // Prevent re-triggering immediately
      } 
      else {
        Serial.println(">> Wrong Card!");
        
        digitalWrite(BUZZER, LOW);
        // Triple beep for wrong card
        for(int i=0; i<3; i++) {
          digitalWrite(BUZZER, HIGH);
          delay(200);
          digitalWrite(BUZZER, LOW);
          delay(200);
        }
      }

      rfid.PICC_HaltA(); // Stop reading
      rfid.PCD_StopCrypto1();
    }
  }

  // Reset flag when the minute passes (so it can trigger tomorrow)
  if (now.minute() != alarmMinute) {
    dispensingDone = false;
  }

  delay(isAlarmActive ? 50 : 1000); // Faster polling when alarm is active for responsive RFID
}

// --- CORE FUNCTIONS ---

bool checkCard() {
  for (byte i = 0; i < 4; i++) {
    if (rfid.uid.uidByte[i] != allowedUID[i]) {
      return false;
    }
  }
  return true;
}

// connectWiFi() removed — Blynk.begin() handles Wi-Fi connection

void handleDispensing() {
  Serial.println("Starting Dispensing Mechanism...");

  // STEP 1: Showcase - Rotate Top Servo to 60° then 120°
  Serial.println("Top Servo -> 60 degrees");
  servoTop.write(60);
  delay(1000);

  Serial.println("Top Servo -> 120 degrees");
  servoTop.write(120);
  delay(1000);

  // STEP 2: Dose Control (Bottom Servo)
  // 6 slots on the bottom disk. Each slot = 30 degrees (180/6) to stay within servo range.
  int slotAngle = 30; // degrees per slot (adjust to match your disk)
  int maxTablets = 6; // physical limit of the bottom disk
  int tabletsToDispense = min(numTablets, maxTablets); // Safety cap

  for (int pill = 0; pill < tabletsToDispense; pill++) {
    int collectAngle = (pill + 1) * slotAngle; // Move to next slot
    servoBottom.write(collectAngle);
    delay(1000); // Wait for pill to drop from top to bottom
    
    // STEP 3: Verify Drop with Ultrasonic (SKIPPED FOR NOW)
    // bool dropped = verifyDrop();
    bool dropped = true; // Assume success since no ultrasonic sensor is connected yet
    
    if (!dropped) {
      Serial.printf("Warning: Pill %d drop not detected! Retrying...\n", pill + 1);
      // Jiggle servo slightly to help pill fall
      servoBottom.write(collectAngle - 5);
      delay(300);
      servoBottom.write(collectAngle + 5);
      delay(300);
      servoBottom.write(collectAngle);
      delay(500);
    } else {
      Serial.printf("Pill %d assumed dropped in slot!\n", pill + 1);
    }
  }

  // STEP 4: Push pills out (Push Servo)
  delay(1000);
  servoPush.write(90);  // Move arm out (reversed direction)
  delay(1000);
  servoPush.write(0); // Return arm
  
  // Return top and bottom servos to 0
  servoTop.write(0);
  servoBottom.write(0);
  
  Serial.println("Dispensing Complete! Please collect medicine.");

  // Play success tone
  digitalWrite(BUZZER, HIGH);
  delay(1000);
  digitalWrite(BUZZER, LOW);
}

// verifyDrop() removed - ultrasonic sensor not connected yet