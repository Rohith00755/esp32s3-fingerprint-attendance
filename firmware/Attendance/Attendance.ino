// Reconstruction for Arduino-ESP32 3.x
#include <Adafruit_Fingerprint.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include "secrets.h"

Adafruit_Fingerprint reader(&Serial1);
bool held = false;

bool sendPunch(uint16_t id) {
  if (WiFi.status() != WL_CONNECTED || time(nullptr) < 1700000000 ||
      strlen(DEVICE_TOKEN) != 64 || !String(WEB_APP).startsWith("https://script.google.com/macros/s/"))
    return false;
  WiFiClientSecure tls;
  tls.setCACert(ROOT_CA);
  HTTPClient http;
  if (!http.begin(tls, WEB_APP)) return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int code = http.POST(String("id=") + id + "&token=" + DEVICE_TOKEN);
  // Apps Script ContentService redirects to a single-use response URL.
  // Fetch it with GET. Never forward the authenticated POST body.
  if (code == 302 || code == 303) {
    String location = http.getLocation();
    http.end();
    tls.stop();
    if (!location.startsWith("https://script.googleusercontent.com/") ||
        !http.begin(tls, location)) return false;
    code = http.GET();
  }
  String result = code == 200 ? http.getString() : "";
  http.end();
  return result == "IN" || result == "OUT";
}

void setup() {
  Serial.begin(115200);
  Serial1.begin(57600, SERIAL_8N1, 15, 16);
  reader.begin(57600);
  if (!reader.verifyPassword()) {
    Serial.println("Check sensor wiring");
    while (true) delay(1000);
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org", "time.google.com");
}

void loop() {
  delay(100);
  int status = reader.getImage();
  if (status == FINGERPRINT_NOFINGER) held = false;
  if (held || status != FINGERPRINT_OK) return;
  held = true;
  bool accepted = reader.image2Tz() == FINGERPRINT_OK &&
                  reader.fingerSearch() == FINGERPRINT_OK &&
                  sendPunch(reader.fingerID);
  rgbLedWrite(48, accepted ? 0 : 30, accepted ? 30 : 0, 0);
  delay(800);
  rgbLedWrite(48, 0, 0, 0);
}
