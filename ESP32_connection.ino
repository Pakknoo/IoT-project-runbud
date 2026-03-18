#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <TinyGPSPlus.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= WIFI =================
const char* ssid = "Pixel_274";
const char* password = "123456789";
const char* serverUrl = "https://hh3dlab.fi/iot26/runbud/";

// ================= HARDWARE PINS =================
#define SERVO_PIN 13
#define BUTTON_PIN 4  // Connect Collision Sensor IN to Pin 4

#define SERVO_LOCK_POS 90
#define SERVO_UNLOCK_POS 0
Servo lockServo;

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= GPS =================
TinyGPSPlus gps;
HardwareSerial gpsSerial(1); // RX=16, TX=17

// ================= STATE =================
String currentStatus = "UNLOCKED";
float distanceRun = 0.0;

// GPS tracking
double lastLat = 0.0;
double lastLng = 0.0;
bool firstFix = true;

// --- FUNCTION PROTOTYPES (This fixes the "not declared" error!) ---
void triggerEmergencyStop();
void checkServerStatus();
void confirmLockToServer();
void sendDistanceUpdate(float dist);

// ==================================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // --- BUTTON SETUP ---
  // INPUT_PULLUP keeps the pin HIGH until the button grounds it (LOW)
  pinMode(BUTTON_PIN, INPUT_PULLUP); 

  // --- LCD SETUP ---
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("RunBud Starting");

  // --- SERVO FIX ---
  lockServo.setPeriodHertz(50); 
  lockServo.attach(SERVO_PIN, 500, 2400); 
  lockServo.write(SERVO_UNLOCK_POS);

  // --- GPS ---
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  // --- WiFi ---
  WiFi.begin(ssid, password);
  lcd.setCursor(0, 1);
  lcd.print("WiFi Connecting.");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected!");
  delay(1500);
}

// ==================================================
void loop() {

  // Always read GPS
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (WiFi.status() != WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Lost!");
    delay(1000);
    return;
  }

  // --- EMERGENCY BUTTON CHECK ---
  // If the collision sensor is pressed, it usually reads LOW
  if (digitalRead(BUTTON_PIN) == LOW) {
    triggerEmergencyStop();
    return; // Skip the rest of the loop and start over
  }

  checkServerStatus();

  // ================= ARMED =================
  if (currentStatus == "ARMED") {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Status: ARMED");

    for (int i = 15; i > 0; i--) {
      lcd.setCursor(0, 1);
      lcd.print("Lock in: ");
      lcd.print(i);
      lcd.print(" sec  ");

      // Responsive wait: Check button 20 times per second instead of freezing
      for(int w=0; w<20; w++) {
        if (digitalRead(BUTTON_PIN) == LOW) { triggerEmergencyStop(); return; }
        delay(50);
      }
    }

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("LOCKING NOW...");
    
    lockServo.write(SERVO_LOCK_POS); 
    delay(800);

    confirmLockToServer();
    currentStatus = "LOCKED";
    lcd.clear();
  }

  // ================= LOCKED =================
  else if (currentStatus == "LOCKED") {

    lcd.setCursor(0, 0);
    lcd.print("Bag LOCKED      ");

    if (gps.location.isValid()) {

      double currentLat = gps.location.lat();
      double currentLng = gps.location.lng();

      if (firstFix) {
        lastLat = currentLat;
        lastLng = currentLng;
        firstFix = false;
        
        lcd.setCursor(0, 1);
        lcd.print("GPS Fix Saved!  ");
      } 
      else {
        double distanceMeters = TinyGPSPlus::distanceBetween(lastLat, lastLng, currentLat, currentLng);

        // Filter GPS noise (< 3 meters ignored)
        if (distanceMeters > 3.0) {
          distanceRun += distanceMeters / 1000.0; 
          sendDistanceUpdate(distanceRun);
          lastLat = currentLat;
          lastLng = currentLng;
        }

        lcd.setCursor(0, 1);
        lcd.print("Dist: ");
        lcd.print(distanceRun, 3);
        lcd.print(" km    ");
      }

    } else {
      lcd.setCursor(0, 1);
      lcd.print("Wait for GPS... ");
    }

    // Responsive Wait: Replaces delay(3000) so the button works instantly
    for(int w=0; w<60; w++) {
      if (digitalRead(BUTTON_PIN) == LOW) { triggerEmergencyStop(); return; }
      delay(50);
    }
  }

  // ================= UNLOCKED =================
  else if (currentStatus == "UNLOCKED") {

    lockServo.write(SERVO_UNLOCK_POS); 

    distanceRun = 0.0;
    firstFix = true;

    lcd.setCursor(0, 0);
    lcd.print("Bag UNLOCKED    ");
    lcd.setCursor(0, 1);
    lcd.print("Set goal on App ");
    
    // Responsive wait
    for(int w=0; w<40; w++) {
      if (digitalRead(BUTTON_PIN) == LOW) { triggerEmergencyStop(); return; }
      delay(50);
    }
  }
}

// ==================================================
// SERVER & EMERGENCY FUNCTIONS
// ==================================================

void triggerEmergencyStop() {
  Serial.println("EMERGENCY STOP PRESSED! Adding 10km...");
  
  // 1. Add 10km to fake out the server goal
  distanceRun += 10.0;
  
  // 2. Update LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("EMERGENCY STOP! ");
  lcd.setCursor(0, 1);
  lcd.print("+10 km added.   ");

  // 3. Send the hacked distance to the server using the normal method
  sendDistanceUpdate(distanceRun);

  // Wait 3 seconds so the screen stays visible and the button doesn't rapidly re-trigger
  delay(3000); 
}

void checkServerStatus() {
  HTTPClient http;
  http.begin(String(serverUrl) + "?action=get_status");
  int code = http.GET();
  if (code > 0) {
    JSONVar obj = JSON.parse(http.getString());
    if (JSON.typeof(obj) != "undefined") {
      currentStatus = (const char*) obj["status"];
    }
  }
  http.end();
}

void confirmLockToServer() {
  HTTPClient http;
  http.begin(String(serverUrl) + "?action=confirm_lock");
  http.GET();
  http.end();
}

void sendDistanceUpdate(float dist) {
  HTTPClient http;
  http.begin(String(serverUrl) + "?action=update_distance&dist=" + String(dist, 3));
  http.GET();
  http.end();
}
