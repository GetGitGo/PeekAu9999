#pragma once

/**
 * 复制为 wifi_credentials.h 后填写已知的 WiFi。
 * 不扫描：上电先直连 NVS 上次（5s），失败再按本表顺序逐个直连（支持隐藏 SSID）。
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
