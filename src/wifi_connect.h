#pragma once

#include <stdint.h>

/** 不扫描：NVS 上次（5s）→ 表中其余 SSID 逐个直连（各 per_ap_timeout_ms） */
bool wifi_connect_known(uint32_t per_ap_timeout_ms);
