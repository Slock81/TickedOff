#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace tickedoff {

struct AppConfig {
  // Time settings (persisted in NVS)
  String tzIana = "UTC";
  String tzPosix = "UTC0";
  bool time24h = false;      // false = 12h with AM/PM, true = 24h
  bool leadingZero = false;  // e.g. 09:30 vs 9:30
  String ntpServer = "pool.ntp.org";

  // Display & unit settings
  bool tempFahrenheit = true; // true = °F, false = °C
  float tempOffsetC = 0.0f;   // indoor enclosure thermal calibration offset
  bool dateMonthFirst = true; // true = MM/DD, false = DD/MM
  bool showWeekdayBar = true;
  bool sundayFirstDay = true;
  uint8_t brightness = 32;    // manual brightness (1..120)
  bool autoBrightness = true; // use LDR on GPIO 35
  uint16_t timePageDurationSec = 30; // TIME / Night Sheep duration
  uint16_t pageDurationSec = 8;      // Other pages duration

  // Enabled daytime display pages
  bool showTimePage = true;
  bool showDatePage = true;
  bool showWeatherPage = true;
  bool showIndoorPage = true;
  bool showBirthdayPage = false;

  // Night schedule (minutes from midnight in local time)
  bool nightModeEnabled = false;
  uint16_t nightStartMin = 22 * 60;
  uint16_t nightEndMin = 7 * 60;
  uint8_t nightBrightness = 8;

  // Enabled nighttime display pages (used during Night Mode)
  bool nightShowSheep = true;
  bool nightShowTime = false;
  bool nightShowWeather = false;
  bool nightShowDate = false;
  bool nightShowIndoor = false;
  bool nightShowBirthday = false;

  // Birthday countdown (month 1..12, day 1..31; 0 = unconfigured)
  uint8_t birthdayMonth = 0;
  uint8_t birthdayDay = 0;

  // Wi-Fi & Weather (used in 5B / 5C)
  String wifiSsid = "";
  String wifiPass = "";
  String weatherProvider = "open-meteo";
  float weatherLat = 0.0f;
  float weatherLon = 0.0f;
  String weatherLabel = "";
};

class ConfigStore {
public:
  bool load(AppConfig& cfg);
  bool save(const AppConfig& cfg);
  bool reset();
};

} // namespace tickedoff
