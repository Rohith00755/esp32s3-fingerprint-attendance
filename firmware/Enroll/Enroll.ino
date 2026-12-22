// Adapted from recovered February 3 enrollment build. Use an empty test sensor.
#include <Adafruit_Fingerprint.h>
#include <HardwareSerial.h>

// ---------------- GLOBAL OBJECTS ----------------
HardwareSerial fpSerial(1);                 // UART1
Adafruit_Fingerprint finger(&fpSerial);



// ---------------- SETUP ----------------
void setup();
void loop();
bool enrollFinger(uint8_t id);
void verifyFinger();
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Fingerprint UART
  fpSerial.begin(57600, SERIAL_8N1, 15, 16); // RX, TX
  finger.begin(57600);

  Serial.println("\n=== ESP32-S3 R307 Fingerprint System ===");

  if (!finger.verifyPassword()) {
    Serial.println("Fingerprint sensor NOT detected");
    while (1) delay(10);
  }


  Serial.println("Fingerprint sensor detected");

  // Select a known unused slot explicitly before enrollment.

  Serial.println("\nCommands:");
  Serial.println("E followed by an unused slot number (example E12)");
  Serial.println("V - Verify fingerprint");
}

// ---------------- LOOP ----------------
void loop() {
  if (!Serial.available()) return;

  char cmd = Serial.read();

  if (cmd == 'E' || cmd == 'e') {
    long nextID = Serial.parseInt();
    if (nextID < 1 || nextID > 127) {
      Serial.println("ID limit reached (1-127)");
      return;
    }

    if (finger.loadModel(nextID) == FINGERPRINT_OK) {
      Serial.println("Occupied slot");
      return;
    }
    enrollFinger(nextID);

  }

  else if (cmd == 'V' || cmd == 'v') {
    verifyFinger();
  }
}

// ---------------- ENROLL FUNCTION ----------------
bool enrollFinger(uint8_t id) {
  int p = -1;

  Serial.print("\nEnrolling ID #");
  Serial.println(id);
  Serial.println("Place finger FLAT and HOLD");

  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (p == FINGERPRINT_NOFINGER) Serial.print(".");
    delay(100);
  }
  Serial.println("\nImage captured");

  if (finger.image2Tz(1) != FINGERPRINT_OK) {
    Serial.println("Bad image, try again");
    return false;
  }

  Serial.println("Remove finger");
  delay(2500);
  while (finger.getImage() != FINGERPRINT_NOFINGER);

  Serial.println("Place SAME finger again");
  p = -1;
  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (p == FINGERPRINT_NOFINGER) Serial.print(".");
    delay(100);
  }
  Serial.println("\nSecond image captured");

  if (finger.image2Tz(2) != FINGERPRINT_OK) {
    Serial.println("Bad second image");
    return false;
  }

  if (finger.createModel() != FINGERPRINT_OK) {
    Serial.println("Fingerprints did not match");
    Serial.println("Tip: same finger, same angle, same pressure");
    return false;
  }

  if (finger.storeModel(id) == FINGERPRINT_OK) {
    Serial.println("Fingerprint enrolled successfully");
    return true;
  }

  Serial.println("Storage failed");
  return false;
}

// ---------------- VERIFY FUNCTION ----------------
void verifyFinger() {
  if (finger.getImage() != FINGERPRINT_OK) {
    Serial.println("No finger detected");
    return;
  }

  if (finger.image2Tz() != FINGERPRINT_OK) {
    Serial.println("Image conversion failed");
    return;
  }

  if (finger.fingerSearch() != FINGERPRINT_OK) {
    Serial.println("No match found");
    return;
  }

  Serial.print("Match found! ID: ");
  Serial.print(finger.fingerID);
  Serial.print("  Confidence: ");
  Serial.println(finger.confidence);
}

