#pragma once

#include <stdint.h>

/** 先连 NVS 中上次成功的 WiFi（5s），超时后再扫描 wifi_credentials.h */
bool wifi_connect_known(uint32_t scan_timeout_ms);
