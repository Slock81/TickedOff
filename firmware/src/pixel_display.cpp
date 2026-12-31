#include "pixel_display.h"
#include "board_tc001.h"

#include <Arduino.h>
#include <ctype.h>
#include <stdio.h>

namespace tickedoff {

struct Glyph {
  char ch;
  uint8_t width;
  uint8_t rows[5]; // MSB-aligned in lower `width` bits
};

// Crisp 5-pixel-tall font optimized for 32x8 LED matrices
static constexpr Glyph FONT_5PX[] = {
    {'0', 3, {0b111, 0b101, 0b101, 0b101, 0b111}},
    {'1', 3, {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', 3, {0b111, 0b001, 0b111, 0b100, 0b111}},
    {'3', 3, {0b111, 0b001, 0b111, 0b001, 0b111}},
    {'4', 3, {0b101, 0b101, 0b111, 0b001, 0b001}},
    {'5', 3, {0b111, 0b100, 0b111, 0b001, 0b111}},
    {'6', 3, {0b111, 0b100, 0b111, 0b101, 0b111}},
    {'7', 3, {0b111, 0b001, 0b001, 0b010, 0b010}},
    {'8', 3, {0b111, 0b101, 0b111, 0b101, 0b111}},
    {'9', 3, {0b111, 0b101, 0b111, 0b001, 0b111}},
    {'A', 3, {0b010, 0b101, 0b111, 0b101, 0b101}},
    {'B', 3, {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'C', 3, {0b111, 0b100, 0b100, 0b100, 0b111}},
    {'D', 3, {0b110, 0b101, 0b101, 0b101, 0b110}},
    {'E', 3, {0b111, 0b100, 0b110, 0b100, 0b111}},
    {'F', 3, {0b111, 0b100, 0b110, 0b100, 0b100}},
    {'G', 3, {0b111, 0b100, 0b101, 0b101, 0b111}},
    {'H', 3, {0b101, 0b101, 0b111, 0b101, 0b101}},
    {'I', 3, {0b111, 0b010, 0b010, 0b010, 0b111}},
    {'J', 3, {0b001, 0b001, 0b001, 0b101, 0b111}},
    {'K', 3, {0b101, 0b101, 0b110, 0b101, 0b101}},
    {'L', 3, {0b100, 0b100, 0b100, 0b100, 0b111}},
    {'M', 5, {0b10001, 0b11011, 0b10101, 0b10001, 0b10001}},
    {'N', 3, {0b111, 0b101, 0b101, 0b101, 0b101}},
    {'O', 3, {0b111, 0b101, 0b101, 0b101, 0b111}},
    {'P', 3, {0b111, 0b101, 0b111, 0b100, 0b100}},
    {'Q', 3, {0b111, 0b101, 0b101, 0b111, 0b001}},
    {'R', 3, {0b110, 0b101, 0b110, 0b101, 0b101}},
    {'S', 3, {0b111, 0b100, 0b111, 0b001, 0b111}},
    {'T', 3, {0b111, 0b010, 0b010, 0b010, 0b010}},
    {'U', 3, {0b101, 0b101, 0b101, 0b101, 0b111}},
    {'V', 3, {0b101, 0b101, 0b101, 0b101, 0b010}},
    {'W', 5, {0b10001, 0b10001, 0b10101, 0b11011, 0b10001}},
    {'X', 3, {0b101, 0b101, 0b010, 0b101, 0b101}},
    {'Y', 3, {0b101, 0b101, 0b010, 0b010, 0b010}},
    {'Z', 3, {0b111, 0b001, 0b010, 0b100, 0b111}},
    {':', 1, {0b0, 0b1, 0b0, 0b1, 0b0}},
    {'.', 1, {0b0, 0b0, 0b0, 0b0, 0b1}},
    {'-', 3, {0b000, 0b000, 0b111, 0b000, 0b000}},
    {'/', 3, {0b001, 0b001, 0b010, 0b100, 0b100}},
    {'%', 3, {0b101, 0b001, 0b010, 0b100, 0b101}},
    {'^', 2, {0b11, 0b11, 0b00, 0b00, 0b00}}, // compact degree symbol
    {' ', 2, {0b00, 0b00, 0b00, 0b00, 0b00}},
};

static const Glyph* findGlyph(char c) {
  char uc = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  for (const auto& g : FONT_5PX) {
    if (g.ch == uc) return &g;
  }
  return nullptr;
}

void PixelDisplay::begin(uint8_t initialBrightness) {
  FastLED.addLeds<WS2812B, tc001::PIN_LED_MATRIX, GRB>(leds_, tc001::MATRIX_NUM_LEDS);
  setBrightness(initialBrightness);
  clear();
  show();
}

void PixelDisplay::setBrightness(uint8_t brightness) {
  if (brightness < 4) brightness = 4;
  if (brightness > 120) brightness = 120; // Safe USB-C power cap
  FastLED.setBrightness(brightness);
}

void PixelDisplay::clear() {
  FastLED.clear(false);
}

void PixelDisplay::show() {
  FastLED.show();
}

void PixelDisplay::setPixel(int x, int y, CRGB color) {
  if (x < 0 || y < 0 || x >= tc001::MATRIX_WIDTH || y >= tc001::MATRIX_HEIGHT) {
    return;
  }
  uint16_t idx = tc001::xyToIndex(static_cast<uint8_t>(x), static_cast<uint8_t>(y));
  if (idx < tc001::MATRIX_NUM_LEDS) {
    leds_[idx] = color;
  }
}

uint8_t PixelDisplay::charWidth(char c) const {
  const Glyph* g = findGlyph(c);
  return g ? g->width : 2;
}

uint8_t PixelDisplay::drawChar(int x, int y, char c, CRGB color) {
  const Glyph* g = findGlyph(c);
  if (!g) return 2;
  for (int row = 0; row < 5; ++row) {
    for (int col = 0; col < g->width; ++col) {
      if (g->rows[row] & (1u << (g->width - 1 - col))) {
        setPixel(x + col, y + row, color);
      }
    }
  }
  return g->width;
}

int PixelDisplay::measureText(const char* text) const {
  int w = 0;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    if (i > 0) w += 1;
    w += charWidth(text[i]);
  }
  return w;
}

void PixelDisplay::drawText(int x, int y, const char* text, CRGB color) {
  int cx = x;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    cx += drawChar(cx, y, text[i], color);
    cx += 1;
  }
}

void PixelDisplay::drawCenteredText(int y, const char* text, CRGB color) {
  int w = measureText(text);
  int x = (tc001::MATRIX_WIDTH - w) / 2;
  drawText(x, y, text, color);
}

void PixelDisplay::drawWeekdayBar(int tmWday, bool sundayFirst, CRGB activeColor, CRGB inactiveColor) {
  // tmWday: 0=Sun..6=Sat
  int activeSlot = sundayFirst ? tmWday : ((tmWday + 6) % 7);
  for (int d = 0; d < 7; ++d) {
    int x0 = 2 + d * 4;
    CRGB c = (d == activeSlot) ? activeColor : inactiveColor;
    setPixel(x0, 7, c);
    setPixel(x0 + 1, 7, c);
    setPixel(x0 + 2, 7, c);
  }
}

void PixelDisplay::renderTimePage(const struct tm& localTm, bool timeValid, const AppConfig& cfg, bool colonOn) {
  clear();
  if (!timeValid) {
    drawCenteredText(1, "--:--", CRGB(255, 80, 0));
    show();
    return;
  }

  int hour = localTm.tm_hour;
  bool isPm = hour >= 12;
  char hourBuf[8];
  char minBuf[8];
  snprintf(minBuf, sizeof(minBuf), "%02d", localTm.tm_min);

  int displayHour = cfg.time24h ? hour : ((hour % 12) == 0 ? 12 : (hour % 12));
  if (cfg.leadingZero) {
    snprintf(hourBuf, sizeof(hourBuf), "%02d", displayHour);
  } else {
    snprintf(hourBuf, sizeof(hourBuf), "%d", displayHour);
  }

  int hw = measureText(hourBuf);
  int cw = charWidth(':'); // Always 1px whether lit or dark -> zero jitter
  int mw = measureText(minBuf);
  int timeW = hw + 1 + cw + 1 + mw;

  int x0 = 0;
  if (cfg.time24h) {
    x0 = (tc001::MATRIX_WIDTH - timeW) / 2;
  } else {
    const char* ampm = isPm ? "PM" : "AM";
    int aw = measureText(ampm);
    int gap = 2;
    x0 = (tc001::MATRIX_WIDTH - (timeW + gap + aw)) / 2;
    drawText(x0 + timeW + gap, 1, ampm, isPm ? CRGB(255, 160, 40) : CRGB(80, 190, 255));
  }

  drawText(x0, 1, hourBuf, CRGB(255, 255, 255));
  if (colonOn) {
    drawChar(x0 + hw + 1, 1, ':', CRGB(255, 255, 255));
  }
  drawText(x0 + hw + 1 + cw + 1, 1, minBuf, CRGB(255, 255, 255));

  if (cfg.showWeekdayBar) {
    drawWeekdayBar(localTm.tm_wday, cfg.sundayFirstDay, CRGB(0, 180, 255), CRGB(18, 18, 28));
  }
  show();
}

void PixelDisplay::renderDatePage(const struct tm& localTm, bool timeValid, const AppConfig& cfg) {
  clear();
  if (!timeValid) {
    drawCenteredText(1, "--/--", CRGB(255, 80, 0));
    show();
    return;
  }
  char buf[24];
  int mon = localTm.tm_mon + 1;
  int day = localTm.tm_mday;
  if (cfg.dateMonthFirst) {
    snprintf(buf, sizeof(buf), "%02d/%02d", mon, day);
  } else {
    snprintf(buf, sizeof(buf), "%02d/%02d", day, mon);
  }
  drawCenteredText(1, buf, CRGB(120, 255, 160));
  if (cfg.showWeekdayBar) {
    drawWeekdayBar(localTm.tm_wday, cfg.sundayFirstDay, CRGB(120, 255, 160), CRGB(18, 28, 18));
  }
  show();
}

void PixelDisplay::drawWeatherIcon(int x0, int y0, int wmoCode, bool isDay) {
  // 8x8 color-coded pixel icons keyed by character:
  // '.'=off, 'Y'=yellow/sun, 'O'=orange, 'W'=white, 'G'=grey, 'B'=blue rain, 'C'=cyan snow, 'M'=moon
  const char* art[8];
  if (wmoCode == 0) {
    if (isDay) {
      static const char* SUN[8] = {
          "...Y....",
          ".Y.Y.Y..",
          "..YYY...",
          "YYYOYYY.",
          "..YYY...",
          ".Y.Y.Y..",
          "...Y....",
          "........",
      };
      memcpy(art, SUN, sizeof(art));
    } else {
      static const char* MOON[8] = {
          "...MM...",
          "..MM....",
          ".MM.....",
          ".MM.....",
          ".MM.....",
          "..MM....",
          "...MM...",
          "........",
      };
      memcpy(art, MOON, sizeof(art));
    }
  } else if (wmoCode == 1 || wmoCode == 2) {
    static const char* PARTLY[8] = {
        ".Y.Y....",
        "..YY....",
        ".YWW....",
        "..WWWW..",
        ".WWWWWW.",
        ".GGGGGG.",
        "........",
        "........",
    };
    memcpy(art, PARTLY, sizeof(art));
  } else if (wmoCode == 3 || wmoCode == 45 || wmoCode == 48) {
    static const char* CLOUD[8] = {
        "........",
        "...WW...",
        "..WWWW..",
        ".WWWWWW.",
        "WWWWWWWW",
        ".GGGGGG.",
        "........",
        "........",
    };
    memcpy(art, CLOUD, sizeof(art));
  } else if ((wmoCode >= 71 && wmoCode <= 77) || wmoCode == 85 || wmoCode == 86) {
    static const char* SNOW[8] = {
        "..WWWW..",
        ".WWWWWW.",
        "GGGGGGGG",
        "........",
        ".C..C...",
        "...C..C.",
        ".C..C...",
        "........",
    };
    memcpy(art, SNOW, sizeof(art));
  } else if (wmoCode >= 95) {
    static const char* STORM[8] = {
        "..GGGG..",
        ".GGGGGG.",
        "GGGGGGGG",
        "...YY...",
        "..YY....",
        "...YY...",
        "..Y.....",
        "........",
    };
    memcpy(art, STORM, sizeof(art));
  } else {
    // Drizzle / Rain
    static const char* RAIN[8] = {
        "..GGGG..",
        ".GGGGGG.",
        "GGGGGGGG",
        "........",
        ".B..B...",
        "B..B..B.",
        "..B..B..",
        "........",
    };
    memcpy(art, RAIN, sizeof(art));
  }

  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      CRGB col = CRGB::Black;
      switch (art[r][c]) {
        case 'Y': col = CRGB(255, 200, 0); break;
        case 'O': col = CRGB(255, 120, 0); break;
        case 'W': col = CRGB(210, 220, 235); break;
        case 'G': col = CRGB(110, 120, 135); break;
        case 'B': col = CRGB(40, 150, 255); break;
        case 'C': col = CRGB(140, 230, 255); break;
        case 'M': col = CRGB(180, 200, 255); break;
        default: continue;
      }
      setPixel(x0 + c, y0 + r, col);
    }
  }
}

void PixelDisplay::renderWeatherPage(const WeatherReading& wx, const AppConfig& cfg) {
  clear();
  if (!wx.valid) {
    drawCenteredText(1, "WX --", CRGB(100, 160, 255));
    show();
    return;
  }

  drawWeatherIcon(1, 0, wx.wmoCode, wx.isDay);

  float t = cfg.tempFahrenheit ? (wx.tempC * 9.0f / 5.0f + 32.0f) : wx.tempC;
  int ti = static_cast<int>(lroundf(t));
  char buf[16];
  snprintf(buf, sizeof(buf), "%d^%c", ti, cfg.tempFahrenheit ? 'F' : 'C');

  // Center temperature in columns 10..31 (22 px wide)
  int tw = measureText(buf);
  int x0 = 10 + (22 - tw) / 2;
  if (x0 < 10) x0 = 10;

  CRGB tempCol = CRGB(255, 255, 255);
  if (wx.tempC <= 0.0f) tempCol = CRGB(100, 200, 255);
  else if (wx.tempC >= 28.0f) tempCol = CRGB(255, 130, 40);

  drawText(x0, 1, buf, tempCol);
  show();
}

void PixelDisplay::renderIndoorPage(const IndoorReading& reading, const AppConfig& cfg) {
  clear();
  if (!reading.valid) {
    drawCenteredText(1, "ERR", CRGB(255, 40, 40));
    show();
    return;
  }
  float t = cfg.tempFahrenheit ? (reading.tempC * 9.0f / 5.0f + 32.0f) : reading.tempC;
  int ti = static_cast<int>(lroundf(t));
  int rh = static_cast<int>(lroundf(reading.humidityPct));

  char tBuf[10];
  char hBuf[10];
  snprintf(tBuf, sizeof(tBuf), "%d^%c", ti, cfg.tempFahrenheit ? 'F' : 'C');
  snprintf(hBuf, sizeof(hBuf), "%d%%", rh);

  int tw = measureText(tBuf);
  int hw = measureText(hBuf);
  int gap = 2;
  int x0 = (tc001::MATRIX_WIDTH - (tw + gap + hw)) / 2;
  drawText(x0, 1, tBuf, CRGB(255, 180, 50));
  drawText(x0 + tw + gap, 1, hBuf, CRGB(80, 200, 255));
  show();
}

} // namespace tickedoff
