#pragma once

#include "config_store.h"
#include "sensor_sht3x.h"
#include "weather_client.h"

#include <FastLED.h>
#include <time.h>

namespace tickedoff {

class PixelDisplay {
public:
  void begin(uint8_t initialBrightness);
  void setBrightness(uint8_t brightness);
  void clear();
  void show();

  void setPixel(int x, int y, CRGB color);
  int measureText(const char* text) const;
  void drawText(int x, int y, const char* text, CRGB color);
  void drawCenteredText(int y, const char* text, CRGB color);
  void drawWeekdayBar(int tmWday, bool sundayFirst, CRGB activeColor, CRGB inactiveColor);

  void renderTimePage(const struct tm& localTm, bool timeValid, const AppConfig& cfg, bool colonOn);
  void renderNightSheepPage(const struct tm& localTm, bool timeValid, const AppConfig& cfg, bool colonOn, uint32_t animTick);
  void renderDatePage(const struct tm& localTm, bool timeValid, const AppConfig& cfg);
  void renderWeatherPage(const WeatherReading& wx, const AppConfig& cfg);
  void renderIndoorPage(const IndoorReading& reading, const AppConfig& cfg);
  void renderBirthdayPage(const struct tm& localTm, bool timeValid, const AppConfig& cfg, uint32_t animTick);

  static int daysUntilBirthday(const struct tm& localTm, uint8_t bdayMonth, uint8_t bdayDay);

private:
  CRGB leds_[256];
  uint8_t drawChar(int x, int y, char c, CRGB color);
  uint8_t charWidth(char c) const;
  void drawWeatherIcon(int x0, int y0, int wmoCode, bool isDay);
  void drawBirthdayCakeIcon(int x0, int y0, uint32_t animTick);
};

} // namespace tickedoff
