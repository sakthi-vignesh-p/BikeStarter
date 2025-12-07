// ----------------------------
// BLYNK TEMPLATE DETAILS
// ----------------------------
#define BLYNK_TEMPLATE_ID "TMPL3b81lVkSm"
#define BLYNK_TEMPLATE_NAME "Vehicle Security System"
#define BLYNK_AUTH_TOKEN "Df7qAxxLT6aiV3BSKDOcO6DJjpQYeB16"

#define BLYNK_PRINT Serial
#define ALERT_VPIN V10     // For showing alert message in Blynk

// ----------------------------
// REQUIRED LIBRARIES
// ----------------------------
#include <Adafruit_Fingerprint.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ----------------------------
// PIN DEFINITIONS
// ----------------------------
#define RELAY_FINGERPRINT 19
#define RELAY_BLYNK1 23
#define RELAY_BLYNK2 22
#define BUZZER_PIN 13

HardwareSerial mySerial(2); // RX=16, TX=17
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "sakthi";
char pass[] = "sakthi#007";

// ----------------------------
// GLOBAL VARIABLES
// ----------------------------
unsigned long lastScanTime = 0;
int wrongCount = 0;
int fingerIDfromBlynk = 0;

const unsigned long SCAN_INTERVAL = 2000;
const unsigned long ENROLL_TIMEOUT = 20000UL;
const int CONFIDENCE_THRESHOLD = 60;

// ----------------------------
// FUNCTION DECLARATIONS
// ----------------------------
int getFingerprintID_Debug();
void enrollFingerprint(uint8_t id);
void deleteFingerprint(uint8_t id);
void beep(unsigned int ms);
void safeDelay(unsigned long ms);
void sendWrongFingerAlert();

// ----------------------------
// SETUP
// ----------------------------
void setup() {
  Serial.begin(115200);
  Serial.println("\nBooting System...");

  pinMode(RELAY_FINGERPRINT, OUTPUT);
  pinMode(RELAY_BLYNK1, OUTPUT);
  pinMode(RELAY_BLYNK2, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RELAY_FINGERPRINT, HIGH);
  digitalWrite(RELAY_BLYNK1, HIGH);
  digitalWrite(RELAY_BLYNK2, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  mySerial.begin(57600, SERIAL_8N1, 16, 17);

  Serial.println("Checking Fingerprint Sensor...");

  if (!finger.verifyPassword()) {
    Serial.println("Fingerprint sensor NOT found! Check wiring and power.");
    while (1) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(200);
      digitalWrite(BUZZER_PIN, LOW);
      delay(800);
    }
  }

  Serial.println("Fingerprint sensor FOUND!");

  finger.getTemplateCount();
  Serial.print(">> Total Fingerprints Stored: ");
  Serial.println(finger.templateCount);

  Serial.println("Connecting to Blynk...");
  Blynk.begin(auth, ssid, pass, "blynk.cloud", 80);
  Serial.println("Blynk Connected!");
}

// ----------------------------
// SEND ALERT TO BLYNK
// ----------------------------
void sendWrongFingerAlert() {
  String msg = "🚨 WRONG FINGERPRINT DETECTED!";
  
  Serial.println("Sending alert to Blynk...");
  Blynk.virtualWrite(ALERT_VPIN, msg);
  Blynk.logEvent("wrong_fingerprint", msg);
}

// ----------------------------
// FINGERPRINT MATCHING
// ----------------------------
int getFingerprintID_Debug() {
  uint8_t p = finger.getImage();

  if (p == FINGERPRINT_NOFINGER) return -2;
  if (p != FINGERPRINT_OK) return -1;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return -1;

  p = finger.fingerSearch();
  if (p != FINGERPRINT_OK) return -1;

  if (finger.confidence < CONFIDENCE_THRESHOLD) return -1;

  Serial.print("✅ MATCH FOUND! ID: ");
  Serial.println(finger.fingerID);

  return finger.fingerID;
}

// ----------------------------
// BLYNK CONTROLS
// ----------------------------
BLYNK_WRITE(V0) {
  bool value = param.asInt();
  digitalWrite(RELAY_BLYNK1, value ? LOW : HIGH);
}

BLYNK_WRITE(V1) {
  bool value = param.asInt();
  digitalWrite(RELAY_BLYNK2, value ? LOW : HIGH);
}

BLYNK_WRITE(V4) {
  fingerIDfromBlynk = param.asInt();
  Serial.print("Finger ID received: ");
  Serial.println(fingerIDfromBlynk);
}

BLYNK_WRITE(V2) {
  if (param.asInt() == 1 && fingerIDfromBlynk >= 1 && fingerIDfromBlynk <= 127) {
    enrollFingerprint((uint8_t)fingerIDfromBlynk);
  }
}

BLYNK_WRITE(V3) {
  if (param.asInt() == 1 && fingerIDfromBlynk >= 1 && fingerIDfromBlynk <= 127) {
    deleteFingerprint((uint8_t)fingerIDfromBlynk);
  }
}

// ----------------------------
// ENROLL FUNCTION
// ----------------------------
void enrollFingerprint(uint8_t id) {
  Serial.print("Enrolling ID: ");
  Serial.println(id);

  int p = -1;
  unsigned long timer = millis();

  Serial.println("Place finger...");
  while ((p = finger.getImage()) != FINGERPRINT_OK) {
    if (millis() - timer > ENROLL_TIMEOUT) return;
    safeDelay(50);
  }

  finger.image2Tz(1);
  Serial.println("Remove finger");
  safeDelay(2000);

  Serial.println("Place again...");
  timer = millis();
  while ((p = finger.getImage()) != FINGERPRINT_OK) {
    if (millis() - timer > ENROLL_TIMEOUT) return;
    safeDelay(50);
  }

  finger.image2Tz(2);

  if (finger.createModel() != FINGERPRINT_OK) return;

  if (finger.storeModel(id) == FINGERPRINT_OK) {
    Serial.println("✅ Stored Successfully!");
    beep(200);
  }
}

// ----------------------------
// DELETE FUNCTION
// ----------------------------
void deleteFingerprint(uint8_t id) {
  if (finger.deleteModel(id) == FINGERPRINT_OK) {
    Serial.println("✅ Deleted");
  }
}

// ----------------------------
// BEEP FUNCTION
// ----------------------------
void beep(unsigned int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

// non-blocking delay
void safeDelay(unsigned long ms) {
  unsigned long t = millis();
  while (millis() - t < ms) {
    Blynk.run();
    delay(1);
  }
}

// ----------------------------
// MAIN LOOP
// ----------------------------
void loop() {
  Blynk.run();

  if (millis() - lastScanTime < SCAN_INTERVAL) return;

  int id = getFingerprintID_Debug();

  if (id >= 0) {
    lastScanTime = millis();
    wrongCount = 0;

    Serial.println(">>> ACCESS GRANTED <<<");

    digitalWrite(RELAY_FINGERPRINT, LOW);
    digitalWrite(RELAY_BLYNK1, LOW);
    digitalWrite(RELAY_BLYNK2, LOW);

    beep(150);

    safeDelay(6000);

    digitalWrite(RELAY_FINGERPRINT, HIGH);
    digitalWrite(RELAY_BLYNK1, HIGH);
    digitalWrite(RELAY_BLYNK2, HIGH);
  }

  // ---------- WRONG FINGER ----------
  else if (id == -1) {
    lastScanTime = millis();
    wrongCount++;

    Serial.println(">>> ACCESS DENIED <<<");

    // Send Blynk alert
    sendWrongFingerAlert();

    // 3 second continuous buzzer
    digitalWrite(BUZZER_PIN, HIGH);
    safeDelay(3000);
    digitalWrite(BUZZER_PIN, LOW);

    // 3 times wrong -> strong alarm
    if (wrongCount >= 3) {
      Serial.println("!!! MULTIPLE WRONG ATTEMPTS !!!");
      Blynk.logEvent("wrong_fingerprint", "🚨 MULTIPLE WRONG ATTEMPTS!");

      for (int i = 0; i < 10; i++) {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(100);
        digitalWrite(BUZZER_PIN, LOW);
        delay(100);
      }

      wrongCount = 0;
    }
  }

  safeDelay(50);
}
