#include "config_store.h"

#include <Preferences.h>

namespace tickedoff {

static constexpr const char* NVS_NAMESPACE = "tickedoff";

bool ConfigStore::load(AppConfig& cfg) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    return false;
  }

  cfg.tzIana = prefs.getString("tz_iana", cfg.tzIana);
  cfg.tzPosix = prefs.getString("tz_posix", cfg.tzPosix);
  cfg.time24h = prefs.getBool("time_24h", cfg.time24h);
  cfg.leadingZero = prefs.getBool("lead_zero", cfg.leadingZero);
  cfg.ntpServer = prefs.getString("ntp_srv", cfg.ntpServer);

  cfg.tempFahrenheit = prefs.getBool("temp_f", cfg.tempFahrenheit);
  cfg.tempOffsetC = prefs.getFloat("temp_off", cfg.tempOffsetC);
  cfg.dateMonthFirst = prefs.getBool("date_md", cfg.dateMonthFirst);
  cfg.showWeekdayBar = prefs.getBool("wk_bar", cfg.showWeekdayBar);
  cfg.sundayFirstDay = prefs.getBool("sun_first", cfg.sundayFirstDay);
  cfg.brightness = prefs.getUChar("bright", cfg.brightness);
  cfg.autoBrightness = prefs.getBool("auto_br", cfg.autoBrightness);
  cfg.timePageDurationSec = prefs.getUShort("time_sec", cfg.timePageDurationSec);
  cfg.pageDurationSec = prefs.getUShort("page_sec", cfg.pageDurationSec);

  cfg.showTimePage = prefs.getBool("pg_time", cfg.showTimePage);
  cfg.showDatePage = prefs.getBool("pg_date", cfg.showDatePage);
  cfg.showWeatherPage = prefs.getBool("pg_wx", cfg.showWeatherPage);
  cfg.showIndoorPage = prefs.getBool("pg_in", cfg.showIndoorPage);
  cfg.showBirthdayPage = prefs.getBool("pg_bday", cfg.showBirthdayPage);

  cfg.nightModeEnabled = prefs.getBool("night_en", cfg.nightModeEnabled);
  cfg.nightStartMin = prefs.getUShort("night_st", cfg.nightStartMin);
  cfg.nightEndMin = prefs.getUShort("night_enm", cfg.nightEndMin);
  cfg.nightBrightness = prefs.getUChar("night_br", cfg.nightBrightness);

  cfg.nightShowSheep = prefs.getBool("n_sheep", cfg.nightShowSheep);
  cfg.nightShowTime = prefs.getBool("n_time", cfg.nightShowTime);
  cfg.nightShowWeather = prefs.getBool("n_wx", cfg.nightShowWeather);
  cfg.nightShowDate = prefs.getBool("n_date", cfg.nightShowDate);
  cfg.nightShowIndoor = prefs.getBool("n_in", cfg.nightShowIndoor);
  cfg.nightShowBirthday = prefs.getBool("n_bday", cfg.nightShowBirthday);

  cfg.birthdayMonth = prefs.getUChar("bday_m", cfg.birthdayMonth);
  cfg.birthdayDay = prefs.getUChar("bday_d", cfg.birthdayDay);

  cfg.wifiSsid = prefs.getString("wifi_ssid", cfg.wifiSsid);
  cfg.wifiPass = prefs.getString("wifi_pass", cfg.wifiPass);
  cfg.weatherProvider = prefs.getString("wx_prov", cfg.weatherProvider);
  cfg.weatherLat = prefs.getFloat("wx_lat", cfg.weatherLat);
  cfg.weatherLon = prefs.getFloat("wx_lon", cfg.weatherLon);
  cfg.weatherLabel = prefs.getString("wx_lbl", cfg.weatherLabel);

  prefs.end();
  return true;
}

bool ConfigStore::save(const AppConfig& cfg) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return false;
  }

  prefs.putString("tz_iana", cfg.tzIana);
  prefs.putString("tz_posix", cfg.tzPosix);
  prefs.putBool("time_24h", cfg.time24h);
  prefs.putBool("lead_zero", cfg.leadingZero);
  prefs.putString("ntp_srv", cfg.ntpServer);

  prefs.putBool("temp_f", cfg.tempFahrenheit);
  prefs.putFloat("temp_off", cfg.tempOffsetC);
  prefs.putBool("date_md", cfg.dateMonthFirst);
  prefs.putBool("wk_bar", cfg.showWeekdayBar);
  prefs.putBool("sun_first", cfg.sundayFirstDay);
  prefs.putUChar("bright", cfg.brightness);
  prefs.putBool("auto_br", cfg.autoBrightness);
  prefs.putUShort("time_sec", cfg.timePageDurationSec);
  prefs.putUShort("page_sec", cfg.pageDurationSec);

  prefs.putBool("pg_time", cfg.showTimePage);
  prefs.putBool("pg_date", cfg.showDatePage);
  prefs.putBool("pg_wx", cfg.showWeatherPage);
  prefs.putBool("pg_in", cfg.showIndoorPage);
  prefs.putBool("pg_bday", cfg.showBirthdayPage);

  prefs.putBool("night_en", cfg.nightModeEnabled);
  prefs.putUShort("night_st", cfg.nightStartMin);
  prefs.putUShort("night_enm", cfg.nightEndMin);
  prefs.putUChar("night_br", cfg.nightBrightness);

  prefs.putBool("n_sheep", cfg.nightShowSheep);
  prefs.putBool("n_time", cfg.nightShowTime);
  prefs.putBool("n_wx", cfg.nightShowWeather);
  prefs.putBool("n_date", cfg.nightShowDate);
  prefs.putBool("n_in", cfg.nightShowIndoor);
  prefs.putBool("n_bday", cfg.nightShowBirthday);

  prefs.putUChar("bday_m", cfg.birthdayMonth);
  prefs.putUChar("bday_d", cfg.birthdayDay);

  prefs.putString("wifi_ssid", cfg.wifiSsid);
  prefs.putString("wifi_pass", cfg.wifiPass);
  prefs.putString("wx_prov", cfg.weatherProvider);
  prefs.putFloat("wx_lat", cfg.weatherLat);
  prefs.putFloat("wx_lon", cfg.weatherLon);
  prefs.putString("wx_lbl", cfg.weatherLabel);

  prefs.end();
  return true;
}

bool ConfigStore::reset() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) {
    return false;
  }
  bool ok = prefs.clear();
  prefs.end();
  return ok;
}

} // namespace tickedoff
