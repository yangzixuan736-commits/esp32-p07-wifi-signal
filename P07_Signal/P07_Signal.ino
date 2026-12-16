#include "Board.h"
#include "Settings.h"
#include <WiFi.h>

bool averageMode = false, connected = false;
uint32_t lastSample = 0, lastRetry = 0, lastLog = 0;
int samples[5] = {};
int countSamples = 0, nextSlot = 0;

void displaySignal() {
  if (countSamples == 0) return;
  int total = 0;
  for (int i = 0; i < countSamples; ++i) total += samples[i];
  int mean = int(roundf(float(total) / countSamples));
  int latest = samples[(nextSlot + 4) % 5];
  int value = averageMode ? mean : latest;
  board::showNumber(value);
  if (value >= -60) board::color(0, 18, 0);
  else if (value >= -70) board::color(16, 12, 0);
  else if (value >= -80) board::color(20, 4, 0);
  else board::color(18, 0, 0);
  Serial.printf("Now %d dBm   mean(%d) %d dBm   display %s\n",
                latest, countSamples, mean, averageMode ? "mean" : "now");
}

void clearSignal() {
  countSamples = 0;
  nextSlot = 0;
  board::dashes();
  board::color(0, 0, 10);
}

void setup() {
  Serial.begin(115200);
  board::beginKeys();
  board::beginDisplay();
  board::beginPixels();
  clearSignal();
  if (!SSID[0]) {
    Serial.println("Fill SSID and PASS in Settings.h first.");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(SSID, PASS);
  lastRetry = millis();
}

void loop() {
  uint32_t now = millis();
  if (board::pressed(0)) {
    averageMode = !averageMode;
    Serial.println(averageMode ? "Mean mode" : "Live mode");
    displaySignal();
  }
  if (!SSID[0] || WiFi.status() != WL_CONNECTED) {
    if (connected) clearSignal();
    connected = false;
    if (now - lastLog >= 5000) {
      lastLog = now;
      Serial.println(SSID[0] ? "Connecting to Wi-Fi" : "Fill Settings.h");
    }
    if (SSID[0] && now - lastRetry >= 20000) {
      lastRetry = now;
      WiFi.reconnect();
    }
  } else if (!connected || now - lastSample >= 1000) {
    connected = true;
    lastSample = now;
    // 只读取当前已连接接入点的 RSSI。
    int rssi = WiFi.RSSI();
    if (rssi < 0 && rssi > -127) {
      samples[nextSlot] = rssi;
      nextSlot = (nextSlot + 1) % 5;
      if (countSamples < 5) ++countSamples;
      displaySignal();
    } else {
      clearSignal();
      Serial.println("No valid RSSI");
    }
  }
  delay(10);
}
