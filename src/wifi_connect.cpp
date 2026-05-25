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

static bool wifi_ssid_equal(const char *a, const char *b) {
  if (!a || !b)
    return false;
  return strcmp(a, b) == 0;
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

  wifi_prepare_sta();
  Serial.printf("[WiFi] connecting %s ...\n", ssid);
  WiFi.begin(ssid, password);
  if (!wifi_wait_connected(timeout_ms))
    return false;

  Serial.printf("[WiFi] OK %s %s\n", ssid, WiFi.localIP().toString().c_str());
  wifi_save_last(ssid, password);
  return true;
}

/** 不扫描：按表顺序直连，跳过已尝试过的 SSID（含隐藏热点） */
static bool wifi_connect_via_list(uint32_t per_ap_timeout_ms,
                                  const char *skip_ssid) {
  if (kWifiCredentialsCount == 0) {
    Serial.println("[WiFi] kWifiCredentials empty");
    return false;
  }

  for (size_t i = 0; i < kWifiCredentialsCount; i++) {
    const char *ssid = kWifiCredentials[i].ssid;
    const char *pass = kWifiCredentials[i].password;
    if (!ssid || !ssid[0] || !pass)
      continue;
    if (skip_ssid && skip_ssid[0] && wifi_ssid_equal(ssid, skip_ssid)) {
      Serial.printf("[WiFi] skip (tried): %s\n", ssid);
      continue;
    }

    Serial.printf("[WiFi] try list[%u]: %s\n", (unsigned)i, ssid);
    if (wifi_try_begin(ssid, pass, per_ap_timeout_ms))
      return true;
  }

  Serial.println("[WiFi] all credentials failed");
  return false;
}

bool wifi_connect_known(uint32_t per_ap_timeout_ms) {
  if (per_ap_timeout_ms == 0)
    per_ap_timeout_ms = kLastConnectTimeoutMs;

  char last_ssid[33] = {};
  char last_pass[65] = {};
  const bool have_last =
      wifi_load_last(last_ssid, sizeof(last_ssid), last_pass, sizeof(last_pass));

  if (have_last) {
    Serial.printf("[WiFi] try last: %s (%lus)\n", last_ssid,
                  (unsigned long)(kLastConnectTimeoutMs / 1000));
    if (wifi_try_begin(last_ssid, last_pass, kLastConnectTimeoutMs))
      return true;
    Serial.println("[WiFi] last failed, try credential list");
  } else {
    Serial.println("[WiFi] no last SSID, try credential list");
  }

  const char *skip = (have_last && last_ssid[0]) ? last_ssid : nullptr;
  return wifi_connect_via_list(per_ap_timeout_ms, skip);
}
