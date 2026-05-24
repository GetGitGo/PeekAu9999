# PeekAu9999

M5Stick S3 显示上海黄金行情（聚合 [Juhe](https://juhe.cn/docs/api/id/29)），约每 3 分钟刷新。

## 配置

| 文件 | 说明 |
|------|------|
| `src/wifi_credentials.h` | WiFi 列表（由 `wifi_credentials.example.h` 复制） |
| `src/juhe_config.h` | API Key（由 `juhe_config.example.h` 复制） |

## 构建

```bash
cd PeekAu9999
pio run -t upload
pio device monitor -b 115200
```
