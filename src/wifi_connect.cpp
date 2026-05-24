#include "wifi_connect.h"
#include "wifi_credentials.h"

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <string.h>

static constexpr uint32_t kLastConnectTimeoutMs = 5000;
static constexpr char kPrefsNamespace[] = "peekau_wifi";
static constexpr char kPrefsKeySsid[] = "ssid";
static constexpr char kPrefsKeyPass[] = "pass";

static void wifi_prepare_sta(void) {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true, true);
  delay(100);
}

static bool wifi_wait_connected(uint32_t timeout_ms) {
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start >= timeout_ms) {
      Serial.println("[WiFi] connect timeout");
      return false;
    }
    delay(250);
    Serial.print('.');
  }
  Serial.println();
  return true;
}

static void wifi_save_last(const char *ssid, const char *password) {
  if (!ssid || !ssid[0] || !password)
    return;
  Preferences prefs;
  if (!prefs.begin(kPrefsNamespace, false))
    return;
  prefs.putString(kPrefsKeySsid, ssid);
  prefs.putString(kPrefsKeyPass, password);
  prefs.end();
  Serial.printf("[WiFi] saved last: %s\n", ssid);
}

static bool wifi_load_last(char *ssid, size_t ssid_len, char *pass, size_t pass_len) {
  if (!ssid || ssid_len == 0 || !pass || pass_len == 0)
    return false;
  ssid[0] = '\0';
  pass[0] = '\0';

  Preferences prefs;
  if (!prefs.begin(kPrefsNamespace, true))
    return false;
  const String saved_ssid = prefs.getString(kPrefsKeySsid, "");
  const String saved_pass = prefs.getString(kPrefsKeyPass, "");
  prefs.end();

  if (saved_ssid.isEmpty())
    return false;

  strncpy(ssid, saved_ssid.c_str(), ssid_len - 1);
  ssid[ssid_len - 1] = '\0';
  strncpy(pass, saved_pass.c_str(), pass_len - 1);
  pass[pass_len - 1] = '\0';
  return true;
}

static bool wifi_try_begin(const char *ssid, const char *password,
                           uint32_t timeout_ms) {
  if (!ssid || !ssid[0] || !password)
    return false;

  Serial.printf("[WiFi] connecting %s ...\n", ssid);
  WiFi.begin(ssid, password);
  if (!wifi_wait_connected(timeout_ms))
    return false;

  Serial.printf("[WiFi] OK %s %s\n", ssid, WiFi.localIP().toString().c_str());
  wifi_save_last(ssid, password);
  return true;
}

/** 掉电记忆：先连上次 SSID（10s），失败再扫描 kWifiCredentials */
static bool wifi_connect_via_scan(uint32_t timeout_ms) {
  if (kWifiCredentialsCount == 0) {
    Serial.println("[WiFi] kWifiCredentials empty");
    return false;
  }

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

  return wifi_try_begin(target.c_str(), bestPass, timeout_ms);
}

bool wifi_connect_known(uint32_t timeout_ms) {
  wifi_prepare_sta();

  char last_ssid[33];
  char last_pass[65];
  if (wifi_load_last(last_ssid, sizeof(last_ssid), last_pass, sizeof(last_pass))) {
    Serial.printf("[WiFi] try last: %s (%lus)\n", last_ssid,
                  (unsigned long)(kLastConnectTimeoutMs / 1000));
    if (wifi_try_begin(last_ssid, last_pass, kLastConnectTimeoutMs))
      return true;
    Serial.println("[WiFi] last failed, scan fallback");
    WiFi.disconnect(true, true);
    delay(100);
  } else {
    Serial.println("[WiFi] no last SSID, scan");
  }

  return wifi_connect_via_scan(timeout_ms);
}
