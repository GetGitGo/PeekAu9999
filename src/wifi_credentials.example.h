#pragma once

/**
 * 复制为 wifi_credentials.h 后填写已知的 WiFi。
 * 掉电会记住上次连上的 SSID/密码；上电先直连上次（5s），失败再扫描本表（取信号最强）。
 */
struct WifiCredential {
  const char *ssid;
  const char *password;
};

static const WifiCredential kWifiCredentials[] = {
    {"xxx", "xxx"},
    // 继续加…
};

static const size_t kWifiCredentialsCount =
    sizeof(kWifiCredentials) / sizeof(kWifiCredentials[0]);
