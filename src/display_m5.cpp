#include "display_m5.h"
#include <M5GFX.h>
#include <M5Unified.h>

// Stick S3 横屏：240 x 135
static constexpr int kLcdW = 240;
static constexpr int kLcdH = 135;

static void lcd_landscape_begin_frame(void) {
  M5.Lcd.setRotation(3); /* 横屏，左右与 rotation 1 对调 */
  M5.Lcd.fillScreen(TFT_WHITE);
  M5.Lcd.setTextColor(TFT_BLACK, TFT_WHITE);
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
  M5.Lcd.setTextSize(2);
  M5.Lcd.setTextDatum(middle_center);
  M5.Lcd.drawString(message, kLcdW / 2, kLcdH / 2);
  M5.Lcd.setTextDatum(top_left);
}

void display_m5_connected(void) {
  lcd_landscape_begin_frame();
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
  M5.Lcd.setCursor(8, 8);
  M5.Lcd.print(quote_time);

  M5.Lcd.setTextSize(4);
  M5.Lcd.setCursor(8, 48);
  M5.Lcd.print(latestpri);
}
