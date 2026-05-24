/**
 * PeekAu9999 — M5Stick S3 上海黄金行情（聚合 Juhe）
 * sched / fetch / display 三任务
 */
#include "display_m5.h"
#include "juhe_config.h"
#include "wifi_connect.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

static const uint32_t WIFI_TIMEOUT_MS = 30000;
static const uint32_t POLL_PERIOD_MS = 3UL * 60UL * 1000UL;

typedef struct {
  char quote_time[24];
  char price[20];
} GoldQuote;

static SemaphoreHandle_t g_fetch_sem;
static QueueHandle_t g_display_queue;
static uint32_t g_juhe_cooldown_until = 0;
static const uint32_t JUHE_COOLDOWN_MS = 30UL * 60UL * 1000UL;

static bool price_valid(const char *p) {
  return p && p[0] && strcmp(p, "--") != 0;
}

static bool pick_row(JsonObject obj, const char *key, char *quote_time,
                     size_t tlen, char *price, size_t plen) {
  JsonObject item = obj[key];
  if (item.isNull())
    return false;
  const char *lp = item["latestpri"];
  const char *tm = item["time"];
  if (!price_valid(lp) || !tm || !tm[0])
    return false;
  strncpy(quote_time, tm, tlen - 1);
  quote_time[tlen - 1] = '\0';
  strncpy(price, lp, plen - 1);
  price[plen - 1] = '\0';
  return true;
}

static bool parse_juhe_gold(const String &body, char *quote_time, size_t tlen,
                            char *price, size_t plen, char *err,
                            size_t errlen) {
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    snprintf(err, errlen, "json err");
    return false;
  }

  const char *code = doc["resultcode"] | "";
  if (strcmp(code, "200") != 0) {
    const char *reason = doc["reason"] | "api err";
    if (strcmp(code, "112") == 0 || strstr(reason, "limit") ||
        strstr(reason, "LIMIT")) {
      g_juhe_cooldown_until = millis() + JUHE_COOLDOWN_MS;
      snprintf(err, errlen, "rate limit");
    } else {
      snprintf(err, errlen, "%.18s", reason);
    }
    return false;
  }

  JsonArray rows = doc["result"].as<JsonArray>();
  if (rows.isNull() || rows.size() == 0) {
    snprintf(err, errlen, "no result");
    return false;
  }

  JsonObject items = rows[0].as<JsonObject>();
  if (items.isNull()) {
    snprintf(err, errlen, "bad shape");
    return false;
  }

  static const char *kPrefer[] = {"Au99.99", "Au(T+D)", "MAUTD", "Au99.95",
                                  nullptr};
  for (const char **k = kPrefer; *k; k++) {
    if (pick_row(items, *k, quote_time, tlen, price, plen))
      return true;
  }

  for (JsonPair kv : items) {
    JsonObject item = kv.value().as<JsonObject>();
    if (item.isNull())
      continue;
    const char *name = item["variety"] | kv.key().c_str();
    const char *lp = item["latestpri"];
    const char *tm = item["time"];
    if (!price_valid(lp) || !tm || !tm[0])
      continue;
    if (name[0] == 'A' && (name[1] == 'u' || name[1] == 'U')) {
      strncpy(quote_time, tm, tlen - 1);
      quote_time[tlen - 1] = '\0';
      strncpy(price, lp, plen - 1);
      price[plen - 1] = '\0';
      return true;
    }
  }

  snprintf(err, errlen, "no gold row");
  return false;
}

static bool http_fetch_body(String *out, char *err, size_t errlen) {
  String url = String(JUHE_GOLD_URL) + "?key=" + JUHE_GOLD_API_KEY + "&v=1";

  HTTPClient http;
  http.setTimeout(15000);
  if (!http.begin(url)) {
    snprintf(err, errlen, "http begin");
    return false;
  }

  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    snprintf(err, errlen, "http %d", code);
    http.end();
    return false;
  }

  *out = http.getString();
  http.end();
  return true;
}

static void scheduler_task(void *arg) {
  (void)arg;
  const TickType_t period = pdMS_TO_TICKS(POLL_PERIOD_MS);
  for (;;) {
    xSemaphoreGive(g_fetch_sem);
    Serial.println("[sched] tick");
    vTaskDelay(period);
  }
}

static void fetch_task(void *arg) {
  (void)arg;
  GoldQuote quote;
  char err[32];

  for (;;) {
    xSemaphoreTake(g_fetch_sem, portMAX_DELAY);

    if (millis() < g_juhe_cooldown_until) {
      Serial.println("[fetch] juhe cooldown, skip");
      continue;
    }

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[fetch] wifi lost");
      continue;
    }

    String body;
    if (!http_fetch_body(&body, err, sizeof(err))) {
      Serial.printf("[fetch] %s\n", err);
      continue;
    }

    if (!parse_juhe_gold(body, quote.quote_time, sizeof(quote.quote_time),
                         quote.price, sizeof(quote.price), err, sizeof(err))) {
      Serial.printf("[fetch] %s\n", err);
      continue;
    }

    Serial.printf("[fetch] %s | %s\n", quote.quote_time, quote.price);
    xQueueOverwrite(g_display_queue, &quote);
  }
}

static void display_task(void *arg) {
  (void)arg;
  GoldQuote quote;

  for (;;) {
    if (xQueueReceive(g_display_queue, &quote, portMAX_DELAY) == pdTRUE) {
      display_m5_quote(quote.quote_time, quote.price);
    }
  }
}

static void start_tasks(void) {
  g_fetch_sem = xSemaphoreCreateBinary();
  g_display_queue = xQueueCreate(1, sizeof(GoldQuote));
  if (!g_fetch_sem || !g_display_queue) {
    Serial.println("[task] create failed");
    return;
  }

  xTaskCreatePinnedToCore(scheduler_task, "sched", 3072, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(fetch_task, "fetch", 12288, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(display_task, "display", 4096, nullptr, 2, nullptr, 1);

  xSemaphoreGive(g_fetch_sem);
  Serial.println("[task] sched / fetch / display started");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== PeekAu9999 ===");

  display_m5_begin();

  if (!wifi_connect_known(WIFI_TIMEOUT_MS)) {
    display_m5_status("wifi fail");
    return;
  }

  display_m5_connected();
  delay(1000);

  start_tasks();
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
