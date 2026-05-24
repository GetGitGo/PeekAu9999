#pragma once

/**
 * 复制为 wifi_credentials.h 后填写已知的 WiFi。
 * 设备会扫描周围热点，仅当 SSID 与下表匹配时才尝试连接（取信号最强的一条）。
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
