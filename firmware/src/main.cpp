#include <Arduino.h>
#include <Wire.h>

#include "board_tc001.h"
#include "config_store.h"
#include "pixel_display.h"
#include "rtc_ds1307.h"
#include "sensor_sht3x.h"
#include "time_manager.h"
#include "weather_client.h"
#include "web_portal.h"
#include "wifi_manager.h"

using namespace tickedoff;

enum class Page : uint8_t {
  NIGHT_SHEEP = 0,
  TIME = 1,
  DATE = 2,
  WEATHER = 3,
  INDOOR = 4,
  BIRTHDAY = 5,
  COUNT = 6,
};

struct Button {
  uint8_t pin;
  int stable = HIGH;
  int lastRead = HIGH;
  unsigned long lastChangeMs = 0;

  void begin() {
    pinMode(pin, INPUT_PULLUP);
    stable = digitalRead(pin);
    lastRead = stable;
  }

  bool pollPressed(unsigned long now) {
    int r = digitalRead(pin);
    if (r != lastRead) {
      lastChangeMs = now;
      lastRead = r;
    }
    if ((now - lastChangeMs) >= 35 && r != stable) {
      stable = r;
      if (stable == LOW) {
        return true;
      }
    }
    return false;
  }
};

static ConfigStore configStore;
static AppConfig appCfg;
static RtcDs1307 rtc;
static SensorSht3x sht3x;
static TimeManager timeMgr;
static PixelDisplay display;
static WifiManager wifiMgr;
static WeatherClient weatherClient;
static WebPortal webPortal;

static Button btnLeft{tc001::PIN_BTN_LEFT};
static Button btnMiddle{tc001::PIN_BTN_MIDDLE};
static Button btnRight{tc001::PIN_BTN_RIGHT};

static Page currentPage = Page::TIME;
static IndoorReading indoorReading;
static unsigned long lastPageSwitchMs = 0;
static unsigned long lastSensorMs = 0;
static unsigned long lastRenderMs = 0;
static unsigned long lastBrightMs = 0;
static uint32_t animTick = 0;
static float smoothedLdr = 2500.0f;

static bool isBirthdayConfigured() {
  return appCfg.birthdayMonth >= 1 && appCfg.birthdayMonth <= 12 &&
         appCfg.birthdayDay >= 1 && appCfg.birthdayDay <= 31;
}

static bool isInNightMode(const struct tm* localTm) {
  if (webPortal.isNightPreviewActive()) {
    return true;
  }
  if (!appCfg.nightModeEnabled || localTm == nullptr) {
    return false;
  }
  uint16_t curMin = static_cast<uint16_t>(localTm->tm_hour * 60 + localTm->tm_min);
  if (appCfg.nightStartMin < appCfg.nightEndMin) {
    return (curMin >= appCfg.nightStartMin && curMin < appCfg.nightEndMin);
  }
  return (curMin >= appCfg.nightStartMin || curMin < appCfg.nightEndMin);
}

static bool isPageEnabled(Page p, bool nightMode) {
  if (nightMode) {
    switch (p) {
      case Page::NIGHT_SHEEP:
        return appCfg.nightShowSheep;
      case Page::TIME:
        return appCfg.nightShowTime;
      case Page::DATE:
        return appCfg.nightShowDate;
      case Page::WEATHER:
        return appCfg.nightShowWeather && weatherClient.isConfigured(appCfg);
      case Page::INDOOR:
        return appCfg.nightShowIndoor;
      case Page::BIRTHDAY:
        return appCfg.nightShowBirthday && isBirthdayConfigured();
      default:
        return false;
    }
  }
  switch (p) {
    case Page::NIGHT_SHEEP:
      return false; // Night-only card
    case Page::TIME:
      return appCfg.showTimePage;
    case Page::DATE:
      return appCfg.showDatePage;
    case Page::WEATHER:
      return appCfg.showWeatherPage && weatherClient.isConfigured(appCfg);
    case Page::INDOOR:
      return appCfg.showIndoorPage;
    case Page::BIRTHDAY:
      return appCfg.showBirthdayPage && isBirthdayConfigured();
    default:
      return false;
  }
}

static Page stepPage(Page from, int delta, bool nightMode) {
  uint8_t count = static_cast<uint8_t>(Page::COUNT);
  uint8_t cur = static_cast<uint8_t>(from);
  for (uint8_t i = 0; i < count; ++i) {
    cur = static_cast<uint8_t>((cur + count + delta) % count);
    Page candidate = static_cast<Page>(cur);
    if (isPageEnabled(candidate, nightMode)) {
      return candidate;
    }
  }
  return nightMode ? Page::NIGHT_SHEEP : Page::TIME;
}

static uint8_t computeBrightness(bool nightMode) {
  if (nightMode) {
    return appCfg.nightBrightness;
  }
  if (!appCfg.autoBrightness) {
    return appCfg.brightness;
  }
  int raw = analogRead(tc001::PIN_ADC_LDR);
  smoothedLdr = smoothedLdr * 0.85f + static_cast<float>(raw) * 0.15f;
  float norm = (smoothedLdr - 1000.0f) / 2500.0f;
  if (norm < 0.0f) norm = 0.0f;
  if (norm > 1.0f) norm = 1.0f;
  return static_cast<uint8_t>(10 + norm * 50.0f);
}

void setup() {
  // Keep buzzer silent immediately at boot
  pinMode(tc001::PIN_BUZZER, OUTPUT);
  digitalWrite(tc001::PIN_BUZZER, LOW);

  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TickedOff Firmware (Milestone 6) ===");

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  btnLeft.begin();
  btnMiddle.begin();
  btnRight.begin();

  Wire.begin(tc001::PIN_I2C_SDA, tc001::PIN_I2C_SCL);
  Wire.setClock(100000);

  configStore.load(appCfg);
  display.begin(appCfg.brightness);
  timeMgr.begin(appCfg, rtc);
  sht3x.read(indoorReading, appCfg.tempOffsetC);

  wifiMgr.begin(appCfg, timeMgr);
  webPortal.begin(appCfg, configStore, timeMgr, wifiMgr, weatherClient, indoorReading);

  Serial.printf("[CFG] tz=%s (%s) | 24h=%d | unit=%s | night=%d | bday=%02u/%02u\n",
                appCfg.tzIana.c_str(),
                appCfg.tzPosix.c_str(),
                appCfg.time24h ? 1 : 0,
                appCfg.tempFahrenheit ? "F" : "C",
                appCfg.nightModeEnabled ? 1 : 0,
                appCfg.birthdayMonth,
                appCfg.birthdayDay);

  unsigned long now = millis();
  lastPageSwitchMs = now;
  lastSensorMs = now;
}

void loop() {
  unsigned long now = millis();

  wifiMgr.loop(appCfg);
  webPortal.loop();
  weatherClient.loop(appCfg, wifiMgr.isStaConnected());

  struct tm localTm;
  bool timeValid = timeMgr.getLocalTime(localTm);
  bool nightMode = isInNightMode(timeValid ? &localTm : nullptr);

  // Button navigation across currently enabled pages
  if (btnLeft.pollPressed(now)) {
    currentPage = stepPage(currentPage, -1, nightMode);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }
  if (btnRight.pollPressed(now)) {
    currentPage = stepPage(currentPage, +1, nightMode);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }
  if (btnMiddle.pollPressed(now)) {
    if (currentPage == Page::TIME || currentPage == Page::NIGHT_SHEEP) {
      appCfg.time24h = !appCfg.time24h;
      configStore.save(appCfg);
    } else if (currentPage == Page::INDOOR || currentPage == Page::WEATHER) {
      appCfg.tempFahrenheit = !appCfg.tempFahrenheit;
      configStore.save(appCfg);
    } else if (currentPage == Page::DATE) {
      appCfg.dateMonthFirst = !appCfg.dateMonthFirst;
      configStore.save(appCfg);
    }
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }

  // Switch immediately if day/night transition or config change disabled current page
  if (!isPageEnabled(currentPage, nightMode)) {
    currentPage = stepPage(currentPage, +1, nightMode);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }

  // Auto page rotation
  if (appCfg.pageDurationSec > 0 && (now - lastPageSwitchMs) >= (appCfg.pageDurationSec * 1000UL)) {
    Page next = stepPage(currentPage, +1, nightMode);
    if (next != currentPage) {
      currentPage = next;
      lastRenderMs = 0;
    }
    lastPageSwitchMs = now;
  }

  // Refresh indoor SHT3x every 10 seconds
  if ((now - lastSensorMs) >= 10000UL) {
    lastSensorMs = now;
    sht3x.read(indoorReading, appCfg.tempOffsetC);
  }

  // Refresh brightness every 500 ms
  if ((now - lastBrightMs) >= 500UL) {
    lastBrightMs = now;
    display.setBrightness(computeBrightness(nightMode));
  }

  // Smooth animation cadence (160ms) for Sheep & Birthday pages, 500ms for static pages
  unsigned long renderInterval =
      (currentPage == Page::NIGHT_SHEEP || currentPage == Page::BIRTHDAY) ? 160UL : 500UL;

  if ((now - lastRenderMs) >= renderInterval) {
    lastRenderMs = now;
    ++animTick;
    bool colonOn = ((now / 500UL) % 2UL) == 0UL;
    switch (currentPage) {
      case Page::NIGHT_SHEEP:
        display.renderNightSheepPage(localTm, timeValid, appCfg, colonOn, animTick);
        break;
      case Page::TIME:
        display.renderTimePage(localTm, timeValid, appCfg, colonOn);
        break;
      case Page::DATE:
        display.renderDatePage(localTm, timeValid, appCfg);
        break;
      case Page::WEATHER:
        display.renderWeatherPage(weatherClient.reading(), appCfg);
        break;
      case Page::INDOOR:
        display.renderIndoorPage(indoorReading, appCfg);
        break;
      case Page::BIRTHDAY:
        display.renderBirthdayPage(localTm, timeValid, appCfg, animTick);
        break;
      default:
        break;
    }
  }
}
