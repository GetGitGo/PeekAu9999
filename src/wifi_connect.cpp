#include "wifi_connect.h"
#include "wifi_credentials.h"
#include <Arduino.h>
#include <WiFi.h>
#include <string.h>

bool wifi_connect_known(uint32_t timeout_ms) {
  if (kWifiCredentialsCount == 0) {
    Serial.println("[WiFi] kWifiCredentials empty");
    return false;
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(100);

  Serial.println("[WiFi] scanning...");
  const int found = WiFi.scanNetworks(/*async=*/false, /*show_hidden=*/true);
  if (found <= 0) {
    Serial.println("[WiFi] no AP in scan");
    WiFi.scanDelete();
    return false;
  }

  int bestScanIdx = -1;
  int bestRssi = -128;
  const char *bestPass = nullptr;

  for (int i = 0; i < found; i++) {
    const String seen = WiFi.SSID(i);
    if (seen.isEmpty())
      continue;

    for (size_t c = 0; c < kWifiCredentialsCount; c++) {
      const char *known = kWifiCredentials[c].ssid;
      if (!known || !known[0])
        continue;
      if (seen != known)
        continue;

      const int rssi = WiFi.RSSI(i);
      Serial.printf("[WiFi] match: %s (%d dBm)\n", known, rssi);
      if (rssi > bestRssi) {
        bestRssi = rssi;
        bestScanIdx = i;
        bestPass = kWifiCredentials[c].password;
      }
      break;
    }
  }

  if (bestScanIdx < 0 || !bestPass) {
    Serial.println("[WiFi] no known SSID in range");
    WiFi.scanDelete();
    return false;
  }

  const String target = WiFi.SSID(bestScanIdx);
  WiFi.scanDelete();

  Serial.printf("[WiFi] connecting %s ...\n", target.c_str());
  WiFi.begin(target.c_str(), bestPass);

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start >= timeout_ms) {
      Serial.println("[WiFi] connect timeout");
      return false;
    }
    delay(250);
    Serial.print('.');
  }

  Serial.printf("\n[WiFi] OK %s\n", WiFi.localIP().toString().c_str());
  return true;
}
