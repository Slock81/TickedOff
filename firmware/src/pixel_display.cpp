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
    {'!', 1, {0b1, 0b1, 0b1, 0b0, 0b1}},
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
  if (brightness < 1) brightness = 1;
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

void PixelDisplay::renderNightSheepPage(const struct tm& localTm,
                                        bool timeValid,
                                        const AppConfig& cfg,
                                        bool colonOn,
                                        uint32_t animTick) {
  clear();

  // Warm dim amber-red digits on left (x = 0..16, no AM/PM)
  const CRGB nightAmber(185, 50, 6);
  if (!timeValid) {
    drawText(0, 1, "--:--", nightAmber);
  } else {
    int hour = localTm.tm_hour;
    int displayHour = cfg.time24h ? hour : ((hour % 12) == 0 ? 12 : (hour % 12));
    char hourBuf[8];
    char minBuf[8];
    snprintf(minBuf, sizeof(minBuf), "%02d", localTm.tm_min);
    if (cfg.leadingZero) {
      snprintf(hourBuf, sizeof(hourBuf), "%02d", displayHour);
    } else {
      snprintf(hourBuf, sizeof(hourBuf), "%d", displayHour);
    }

    int hw = measureText(hourBuf);
    int cw = charWidth(':');
    int mw = measureText(minBuf);
    int timeW = hw + 1 + cw + 1 + mw;
    int x0 = (17 - timeW) / 2;
    if (x0 < 0) x0 = 0;

    drawText(x0, 1, hourBuf, nightAmber);
    if (colonOn) {
      drawChar(x0 + hw + 1, 1, ':', nightAmber);
    }
    drawText(x0 + hw + 1 + cw + 1, 1, minBuf, nightAmber);
  }

  // Right playfield: x = 19..31 (13x8), toned-down sleepy night palette
  const CRGB grassCol(5, 18, 5);
  for (int x = 19; x <= 31; ++x) {
    setPixel(x, 7, grassCol);
  }

  // Stationary brown wooden fence centered at x = 25..26 (y = 4..6)
  const CRGB woodDark(55, 28, 10);
  const CRGB woodLight(72, 38, 14);
  setPixel(25, 4, woodLight);
  setPixel(25, 5, woodDark);
  setPixel(25, 6, woodDark);
  setPixel(26, 5, woodLight);

  // Relaxed 26-tick cycle (~4.4s per sheep at 170 ms/tick):
  //   ticks 0..16: sheep runs left -> right across x=19..31, jumping over fence at x=25
  //   ticks 17..25: ~1.5s calm breather before the next sheep enters
  constexpr uint32_t CYCLE_TICKS = 26u;
  uint32_t t = animTick % CYCLE_TICKS;
  uint32_t sheepIdx = animTick / CYCLE_TICKS;

  if (t <= 16u) {
    // Muted, warm-desaturated flock wool palette (bedroom-friendly)
    static const CRGB FLOCK_WOOL[5] = {
        CRGB(78, 66, 54), // soft warm cream
        CRGB(68, 54, 44), // dusty beige
        CRGB(56, 52, 50), // soft warm grey
        CRGB(76, 50, 32), // cozy muted brown sheep
        CRGB(72, 66, 60), // dim moonlight ivory
    };
    const CRGB wool = FLOCK_WOOL[sheepIdx % 5u];
    const CRGB face(34, 24, 20);

    // Parabolic jump arc as sheep clears the stationary fence (ticks 6..11)
    int yOff = 0;
    if (t == 6u || t == 11u) yOff = -1;
    else if (t == 7u || t == 10u) yOff = -2;
    else if (t == 8u || t == 9u) yOff = -3;

    int sx = 15 + static_cast<int>(t); // nose enters at x=19 on t=0, tail exits x=31 on t=16
    int sy = 3 + yOff;

    auto putClipped = [this](int px, int py, CRGB c) {
      if (px >= 19 && px <= 31 && py >= 0 && py <= 6) {
        setPixel(px, py, c);
      }
    };

    // Top fluff
    putClipped(sx + 1, sy, wool);
    putClipped(sx + 2, sy, wool);
    // Mid body + face (facing right)
    putClipped(sx + 0, sy + 1, wool);
    putClipped(sx + 1, sy + 1, wool);
    putClipped(sx + 2, sy + 1, wool);
    putClipped(sx + 3, sy + 1, wool);
    putClipped(sx + 4, sy + 1, face);
    // Lower body + snout
    putClipped(sx + 0, sy + 2, wool);
    putClipped(sx + 1, sy + 2, wool);
    putClipped(sx + 2, sy + 2, wool);
    putClipped(sx + 3, sy + 2, wool);
    putClipped(sx + 4, sy + 2, face);
    // Legs (tucked mid-jump, alternating trot on ground)
    if (yOff < 0 || (t & 1u) == 0u) {
      putClipped(sx + 1, sy + 3, face);
      putClipped(sx + 3, sy + 3, face);
    } else {
      putClipped(sx + 0, sy + 3, face);
      putClipped(sx + 2, sy + 3, face);
    }
  }

  show();
}

static int64_t civilToDays(int y, int m, int d) {
  y -= (m <= 2) ? 1 : 0;
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = static_cast<unsigned>(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
}

static bool isLeapYear(int y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int PixelDisplay::daysUntilBirthday(const struct tm& localTm, uint8_t bdayMonth, uint8_t bdayDay) {
  if (bdayMonth < 1 || bdayMonth > 12 || bdayDay < 1 || bdayDay > 31) {
    return -1;
  }
  int curY = localTm.tm_year + 1900;
  int curM = localTm.tm_mon + 1;
  int curD = localTm.tm_mday;

  int64_t today = civilToDays(curY, curM, curD);

  int targetY = curY;
  int targetD = bdayDay;
  if (bdayMonth == 2 && bdayDay == 29 && !isLeapYear(targetY)) {
    targetD = 28;
  }
  int64_t target = civilToDays(targetY, bdayMonth, targetD);
  if (target < today) {
    targetY = curY + 1;
    targetD = bdayDay;
    if (bdayMonth == 2 && bdayDay == 29 && !isLeapYear(targetY)) {
      targetD = 28;
    }
    target = civilToDays(targetY, bdayMonth, targetD);
  }
  return static_cast<int>(target - today);
}

void PixelDisplay::drawBirthdayCakeIcon(int x0, int y0, uint32_t animTick) {
  // 8x8 Birthday Cake with flickering candle flame
  // 'F'=flame, 'C'=candle, 'P'=pink frosting, 'S'=sprinkle, 'K'=golden cake, 'L'=plate
  static const char* CAKE[8] = {
      "...F....",
      "...f....",
      "...C....",
      ".PSPSPP.",
      ".PPPPPP.",
      ".KKKKKK.",
      ".KKKKKK.",
      "LLLLLLLL",
  };
  bool flicker = (animTick & 1u) != 0u;
  for (int r = 0; r < 8; ++r) {
    for (int c = 0; c < 8; ++c) {
      CRGB col = CRGB::Black;
      switch (CAKE[r][c]) {
        case 'F': col = flicker ? CRGB(255, 220, 40) : CRGB(255, 130, 0); break;
        case 'f': col = flicker ? CRGB(255, 130, 0) : CRGB(255, 230, 60); break;
        case 'C': col = CRGB(230, 235, 245); break;
        case 'P': col = CRGB(255, 70, 150); break;
        case 'S': col = CRGB(80, 230, 255); break;
        case 'K': col = CRGB(230, 165, 65); break;
        case 'L': col = CRGB(130, 140, 160); break;
        default: continue;
      }
      setPixel(x0 + c, y0 + r, col);
    }
  }
}

void PixelDisplay::renderBirthdayPage(const struct tm& localTm,
                                      bool timeValid,
                                      const AppConfig& cfg,
                                      uint32_t animTick) {
  clear();
  drawBirthdayCakeIcon(1, 0, animTick);

  if (!timeValid) {
    drawText(11, 1, "--D", CRGB(255, 120, 180));
    show();
    return;
  }

  int days = daysUntilBirthday(localTm, cfg.birthdayMonth, cfg.birthdayDay);
  if (days < 0) {
    drawText(11, 1, "SET", CRGB(255, 120, 180));
    show();
    return;
  }

  if (days == 0) {
    // IT'S YOUR BIRTHDAY! Festive cycling colors + confetti
    static const CRGB PARTY_COLS[4] = {
        CRGB(255, 210, 40),
        CRGB(255, 80, 180),
        CRGB(80, 220, 255),
        CRGB(120, 255, 120),
    };
    CRGB c = PARTY_COLS[animTick % 4u];
    const char* msg = "HBD!";
    int tw = measureText(msg);
    int x0 = 10 + (22 - tw) / 2;
    drawText(x0, 1, msg, c);
    // Subtle twinkling confetti on row 7
    setPixel(12 + static_cast<int>((animTick * 3u) % 18u), 7, PARTY_COLS[(animTick + 1u) % 4u]);
    setPixel(11 + static_cast<int>((animTick * 7u) % 19u), 0, PARTY_COLS[(animTick + 2u) % 4u]);
  } else {
    char buf[12];
    snprintf(buf, sizeof(buf), "%dD", days);
    int tw = measureText(buf);
    int x0 = 10 + (22 - tw) / 2;
    if (x0 < 10) x0 = 10;
    drawText(x0, 1, buf, CRGB(255, 190, 80));
  }

  show();
}

} // namespace tickedoff
