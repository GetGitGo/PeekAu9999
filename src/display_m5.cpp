#include "display_m5.h"
#include <M5GFX.h>
#include <M5Unified.h>

// Stick S3 横屏：240 x 135
static constexpr int kLcdW = 240;
static constexpr int kLcdH = 135;
static constexpr uint16_t kBg = TFT_BLACK;
static constexpr uint16_t kTimeColor = TFT_GREEN;
static constexpr uint16_t kPriceColor = TFT_YELLOW;
static constexpr uint16_t kStatusColor = TFT_WHITE;

static void lcd_landscape_begin_frame(void) {
  M5.Lcd.setRotation(3);
  M5.Lcd.fillScreen(kBg);
}

void display_m5_begin(void) {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setBrightness(128);
  lcd_landscape_begin_frame();
}

void display_m5_status(const char *message) {
  if (!message)
    message = "";
  lcd_landscape_begin_frame();
  M5.Lcd.setTextColor(kStatusColor, kBg);
  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextDatum(middle_center);
  M5.Lcd.drawString(message, kLcdW / 2, kLcdH / 2);
  M5.Lcd.setTextDatum(top_left);
}

void display_m5_connected(void) {
  lcd_landscape_begin_frame();
  M5.Lcd.setTextColor(kTimeColor, kBg);
  M5.Lcd.setTextSize(3);
  M5.Lcd.setTextDatum(middle_center);
  M5.Lcd.drawString("CONNECTED", kLcdW / 2, kLcdH / 2);
  M5.Lcd.setTextDatum(top_left);
}

void display_m5_quote(const char *quote_time, const char *latestpri) {
  if (!quote_time)
    quote_time = "";
  if (!latestpri)
    latestpri = "--";

  lcd_landscape_begin_frame();

  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextColor(kTimeColor, kBg);
  M5.Lcd.setCursor(8, 8);
  M5.Lcd.print(quote_time);

  M5.Lcd.setTextSize(4);
  M5.Lcd.setTextColor(kPriceColor, kBg);
  M5.Lcd.setCursor(8, 48);
  M5.Lcd.print(latestpri);
}
