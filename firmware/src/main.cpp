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
  TIME = 0,
  DATE = 1,
  WEATHER = 2,
  INDOOR = 3,
  COUNT = 4,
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
static float smoothedLdr = 2500.0f;

static bool isPageEnabled(Page p) {
  switch (p) {
    case Page::TIME:
      return appCfg.showTimePage;
    case Page::DATE:
      return appCfg.showDatePage;
    case Page::WEATHER:
      return appCfg.showWeatherPage && weatherClient.isConfigured(appCfg);
    case Page::INDOOR:
      return appCfg.showIndoorPage;
    default:
      return false;
  }
}

static Page stepPage(Page from, int delta) {
  uint8_t count = static_cast<uint8_t>(Page::COUNT);
  uint8_t cur = static_cast<uint8_t>(from);
  for (uint8_t i = 0; i < count; ++i) {
    cur = static_cast<uint8_t>((cur + count + delta) % count);
    Page candidate = static_cast<Page>(cur);
    if (isPageEnabled(candidate)) {
      return candidate;
    }
  }
  return Page::TIME; // Fallback if all disabled
}

static uint8_t computeBrightness(const struct tm* localTm) {
  if (appCfg.nightModeEnabled && localTm != nullptr) {
    uint16_t curMin = static_cast<uint16_t>(localTm->tm_hour * 60 + localTm->tm_min);
    bool inNight = false;
    if (appCfg.nightStartMin < appCfg.nightEndMin) {
      inNight = (curMin >= appCfg.nightStartMin && curMin < appCfg.nightEndMin);
    } else {
      inNight = (curMin >= appCfg.nightStartMin || curMin < appCfg.nightEndMin);
    }
    if (inNight) {
      return appCfg.nightBrightness;
    }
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
  Serial.println("\n=== TickedOff Firmware (Milestone 5C) ===");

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

  Serial.printf("[CFG] tz=%s (%s) | 24h=%d | lead0=%d | unit=%s | wx=%s(%.4f,%.4f)\n",
                appCfg.tzIana.c_str(),
                appCfg.tzPosix.c_str(),
                appCfg.time24h ? 1 : 0,
                appCfg.leadingZero ? 1 : 0,
                appCfg.tempFahrenheit ? "F" : "C",
                appCfg.weatherLabel.c_str(),
                appCfg.weatherLat,
                appCfg.weatherLon);

  unsigned long now = millis();
  lastPageSwitchMs = now;
  lastSensorMs = now;
}

void loop() {
  unsigned long now = millis();

  wifiMgr.loop(appCfg);
  webPortal.loop();
  weatherClient.loop(appCfg, wifiMgr.isStaConnected());

  // Button navigation across enabled pages
  if (btnLeft.pollPressed(now)) {
    currentPage = stepPage(currentPage, -1);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }
  if (btnRight.pollPressed(now)) {
    currentPage = stepPage(currentPage, +1);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }
  if (btnMiddle.pollPressed(now)) {
    if (currentPage == Page::TIME) {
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

  // Ensure current page is still enabled after config changes
  if (!isPageEnabled(currentPage)) {
    currentPage = stepPage(currentPage, +1);
    lastRenderMs = 0;
  }

  // Auto page rotation
  if (appCfg.pageDurationSec > 0 && (now - lastPageSwitchMs) >= (appCfg.pageDurationSec * 1000UL)) {
    currentPage = stepPage(currentPage, +1);
    lastPageSwitchMs = now;
    lastRenderMs = 0;
  }

  // Refresh indoor SHT3x every 10 seconds
  if ((now - lastSensorMs) >= 10000UL) {
    lastSensorMs = now;
    sht3x.read(indoorReading, appCfg.tempOffsetC);
  }

  // Refresh brightness every 500 ms
  struct tm localTm;
  bool timeValid = timeMgr.getLocalTime(localTm);
  if ((now - lastBrightMs) >= 500UL) {
    lastBrightMs = now;
    display.setBrightness(computeBrightness(timeValid ? &localTm : nullptr));
  }

  // Render at 2 Hz
  if ((now - lastRenderMs) >= 500UL) {
    lastRenderMs = now;
    bool colonOn = ((now / 500UL) % 2UL) == 0UL;
    switch (currentPage) {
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
      default:
        break;
    }
  }
}
