#include "web_portal.h"
#include "pixel_display.h"
#include "web_ui.h"

#include <Arduino.h>
#include <Update.h>
#include <WiFi.h>
#include <stdio.h>

namespace tickedoff {

static String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if (c >= 0x20) {
      out += c;
    }
  }
  return out;
}

bool WebPortal::isPrivateLanIp(IPAddress ip) const {
  if (ip[0] == 10) return true;
  if (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31) return true;
  if (ip[0] == 192 && ip[1] == 168) return true;
  return false;
}

bool WebPortal::isAllowedHostHeader(const String& rawHost) const {
  if (rawHost.length() == 0) return false;
  String host = rawHost;
  int colon = host.indexOf(':');
  if (colon >= 0) {
    host = host.substring(0, colon);
  }
  host.toLowerCase();

  if (host == "tickedoff.local") return true;
  if (wifiMgr_ && wifiMgr_->isStaConnected() && host == WiFi.localIP().toString()) return true;
  if (wifiMgr_ && wifiMgr_->isApActive() && host == WiFi.softAPIP().toString()) return true;
  return false;
}

bool WebPortal::enforceLanSecurity(bool isPost) {
  IPAddress clientIp = server_.client().remoteIP();
  if (!isPrivateLanIp(clientIp)) {
    Serial.printf("[SEC] Blocked non-LAN IP: %s\n", clientIp.toString().c_str());
    server_.send(403, "text/plain", "Forbidden: LAN access only");
    return false;
  }

  // When connected to home Wi-Fi, enforce same-subnet client IP
  if (wifiMgr_ && wifiMgr_->isStaConnected()) {
    IPAddress localIp = WiFi.localIP();
    IPAddress mask = WiFi.subnetMask();
    for (int i = 0; i < 4; ++i) {
      if ((clientIp[i] & mask[i]) != (localIp[i] & mask[i])) {
        Serial.printf("[SEC] Blocked cross-subnet IP: %s\n", clientIp.toString().c_str());
        server_.send(403, "text/plain", "Forbidden: same Wi-Fi subnet required");
        return false;
      }
    }
  }

  // DNS rebinding guard (skip strict host check only in captive portal redirect mode)
  if (!(wifiMgr_ && wifiMgr_->isApActive() && !isPost)) {
    if (!isAllowedHostHeader(server_.hostHeader())) {
      Serial.printf("[SEC] Blocked Host header: %s\n", server_.hostHeader().c_str());
      server_.send(403, "text/plain", "Forbidden: invalid Host header");
      return false;
    }
  }

  // Basic CSRF / Origin check on POST requests
  if (isPost && server_.hasHeader("Origin")) {
    String origin = server_.header("Origin");
    origin.replace("http://", "");
    origin.replace("https://", "");
    int slash = origin.indexOf('/');
    if (slash >= 0) origin = origin.substring(0, slash);
    if (!isAllowedHostHeader(origin)) {
      Serial.printf("[SEC] Blocked POST Origin: %s\n", origin.c_str());
      server_.send(403, "text/plain", "Forbidden: cross-origin POST blocked");
      return false;
    }
  }

  return true;
}

void WebPortal::begin(AppConfig& cfg,
                      ConfigStore& store,
                      TimeManager& timeMgr,
                      WifiManager& wifiMgr,
                      WeatherClient& weather,
                      const IndoorReading& indoor) {
  cfg_ = &cfg;
  store_ = &store;
  timeMgr_ = &timeMgr;
  wifiMgr_ = &wifiMgr;
  weather_ = &weather;
  indoor_ = &indoor;

  const char* headerKeys[] = {"Origin", "Host"};
  server_.collectHeaders(headerKeys, 2);

  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/config", HTTP_POST, [this]() { handleConfigPost(); });
  server_.on("/api/weather/refresh", HTTP_POST, [this]() { handleWeatherRefresh(); });
  server_.on("/api/night/preview", HTTP_POST, [this]() { handleNightPreview(); });
  server_.on("/api/wifi", HTTP_POST, [this]() { handleWifiPost(); });
  server_.on("/api/ota", HTTP_POST, [this]() { handleOtaDone(); }, [this]() { handleOtaUpload(); });
  server_.onNotFound([this]() { handleNotFound(); });

  server_.begin();
  Serial.println("[WEB] LAN-only HTTP server started on port 80");
}

bool WebPortal::isNightPreviewActive() const {
  return nightPreviewUntilMs_ != 0 && static_cast<long>(nightPreviewUntilMs_ - millis()) > 0;
}

void WebPortal::loop() {
  server_.handleClient();
  if (pendingReboot_ && millis() >= rebootAtMs_) {
    Serial.println("[WEB] Rebooting...");
    delay(100);
    ESP.restart();
  }
}

void WebPortal::handleRoot() {
  if (!enforceLanSecurity(false)) return;
  server_.sendHeader("Cache-Control", "no-store");
  server_.send_P(200, "text/html", INDEX_HTML);
}

void WebPortal::handleNotFound() {
  if (!enforceLanSecurity(false)) return;
  if (wifiMgr_ && wifiMgr_->isApActive()) {
    server_.sendHeader("Location", "http://192.168.4.1/", true);
    server_.send(302, "text/plain", "");
    return;
  }
  server_.send(404, "text/plain", "Not Found");
}

void WebPortal::handleStatus() {
  if (!enforceLanSecurity(false)) return;

  char localStr[32] = "Unsynced";
  char utcStr[32] = "Unsynced";
  char lastSyncStr[32] = "Never";
  struct tm tmBuf;

  if (timeMgr_->getLocalTime(tmBuf)) {
    strftime(localStr, sizeof(localStr), "%Y-%m-%d %H:%M:%S %Z", &tmBuf);
  }
  if (timeMgr_->getUtcTime(tmBuf)) {
    strftime(utcStr, sizeof(utcStr), "%Y-%m-%d %H:%M:%S UTC", &tmBuf);
  }
  if (timeMgr_->lastSyncEpoch() > 0) {
    time_t ls = timeMgr_->lastSyncEpoch();
    gmtime_r(&ls, &tmBuf);
    strftime(lastSyncStr, sizeof(lastSyncStr), "%H:%M:%S UTC", &tmBuf);
  }

  char indoorStr[40] = "N/A";
  if (indoor_ && indoor_->valid) {
    float t = cfg_->tempFahrenheit ? (indoor_->tempC * 9.0f / 5.0f + 32.0f) : indoor_->tempC;
    snprintf(indoorStr, sizeof(indoorStr), "%.1f %s / %.0f%%",
             t, cfg_->tempFahrenheit ? "F" : "C", indoor_->humidityPct);
  }

  char outdoorStr[64] = "Not configured";
  if (weather_ && weather_->isConfigured(*cfg_)) {
    const WeatherReading& wx = weather_->reading();
    if (wx.valid) {
      float t = cfg_->tempFahrenheit ? (wx.tempC * 9.0f / 5.0f + 32.0f) : wx.tempC;
      snprintf(outdoorStr, sizeof(outdoorStr), "%.0f %s (%s)",
               t, cfg_->tempFahrenheit ? "F" : "C", WeatherClient::wmoToText(wx.wmoCode));
    } else if (wx.lastError.length() > 0) {
      snprintf(outdoorStr, sizeof(outdoorStr), "Error: %s", wx.lastError.c_str());
    } else {
      snprintf(outdoorStr, sizeof(outdoorStr), "Pending sync...");
    }
  }

  char bdayStr[40] = "Not set";
  if (cfg_->birthdayMonth >= 1 && cfg_->birthdayMonth <= 12 &&
      cfg_->birthdayDay >= 1 && cfg_->birthdayDay <= 31 &&
      timeMgr_->getLocalTime(tmBuf)) {
    int d = PixelDisplay::daysUntilBirthday(tmBuf, cfg_->birthdayMonth, cfg_->birthdayDay);
    if (d == 0) {
      snprintf(bdayStr, sizeof(bdayStr), "HAPPY BIRTHDAY!");
    } else if (d > 0) {
      snprintf(bdayStr, sizeof(bdayStr), "%d day%s away", d, d == 1 ? "" : "s");
    }
  }

  const char* wifiMode = wifiMgr_->isStaConnected() ? "Wi-Fi" : (wifiMgr_->isApActive() ? "Setup AP" : "Connecting");

  String json = "{";
  json += "\"syncState\":\"" + String(timeMgr_->syncStateStr()) + "\",";
  json += "\"localTime\":\"" + jsonEscape(localStr) + "\",";
  json += "\"utcTime\":\"" + jsonEscape(utcStr) + "\",";
  json += "\"lastSync\":\"" + jsonEscape(lastSyncStr) + "\",";
  json += "\"indoor\":\"" + jsonEscape(indoorStr) + "\",";
  json += "\"outdoor\":\"" + jsonEscape(outdoorStr) + "\",";
  json += "\"birthdayStatus\":\"" + jsonEscape(bdayStr) + "\",";
  json += "\"wifiMode\":\"" + String(wifiMode) + "\",";
  json += "\"ip\":\"" + jsonEscape(wifiMgr_->ipString()) + "\",";
  json += "\"rssi\":" + String(wifiMgr_->rssi()) + ",";
  json += "\"tzIana\":\"" + jsonEscape(cfg_->tzIana) + "\",";
  json += "\"tzPosix\":\"" + jsonEscape(cfg_->tzPosix) + "\",";
  json += "\"time24h\":" + String(cfg_->time24h ? "true" : "false") + ",";
  json += "\"leadingZero\":" + String(cfg_->leadingZero ? "true" : "false") + ",";
  json += "\"dateMonthFirst\":" + String(cfg_->dateMonthFirst ? "true" : "false") + ",";
  json += "\"showWeekdayBar\":" + String(cfg_->showWeekdayBar ? "true" : "false") + ",";
  json += "\"sundayFirstDay\":" + String(cfg_->sundayFirstDay ? "true" : "false") + ",";
  json += "\"ntpServer\":\"" + jsonEscape(cfg_->ntpServer) + "\",";
  json += "\"tempFahrenheit\":" + String(cfg_->tempFahrenheit ? "true" : "false") + ",";
  json += "\"tempOffsetC\":" + String(cfg_->tempOffsetC, 1) + ",";
  json += "\"brightness\":" + String(cfg_->brightness) + ",";
  json += "\"autoBrightness\":" + String(cfg_->autoBrightness ? "true" : "false") + ",";
  json += "\"timePageDurationSec\":" + String(cfg_->timePageDurationSec) + ",";
  json += "\"pageDurationSec\":" + String(cfg_->pageDurationSec) + ",";
  json += "\"showTimePage\":" + String(cfg_->showTimePage ? "true" : "false") + ",";
  json += "\"showDatePage\":" + String(cfg_->showDatePage ? "true" : "false") + ",";
  json += "\"showWeatherPage\":" + String(cfg_->showWeatherPage ? "true" : "false") + ",";
  json += "\"showIndoorPage\":" + String(cfg_->showIndoorPage ? "true" : "false") + ",";
  json += "\"showBirthdayPage\":" + String(cfg_->showBirthdayPage ? "true" : "false") + ",";
  json += "\"nightModeEnabled\":" + String(cfg_->nightModeEnabled ? "true" : "false") + ",";
  json += "\"nightStartMin\":" + String(cfg_->nightStartMin) + ",";
  json += "\"nightEndMin\":" + String(cfg_->nightEndMin) + ",";
  json += "\"nightBrightness\":" + String(cfg_->nightBrightness) + ",";
  json += "\"nightShowSheep\":" + String(cfg_->nightShowSheep ? "true" : "false") + ",";
  json += "\"nightShowTime\":" + String(cfg_->nightShowTime ? "true" : "false") + ",";
  json += "\"nightShowWeather\":" + String(cfg_->nightShowWeather ? "true" : "false") + ",";
  json += "\"nightShowDate\":" + String(cfg_->nightShowDate ? "true" : "false") + ",";
  json += "\"nightShowIndoor\":" + String(cfg_->nightShowIndoor ? "true" : "false") + ",";
  json += "\"nightShowBirthday\":" + String(cfg_->nightShowBirthday ? "true" : "false") + ",";
  json += "\"birthdayMonth\":" + String(cfg_->birthdayMonth) + ",";
  json += "\"birthdayDay\":" + String(cfg_->birthdayDay) + ",";
  json += "\"nightPreviewActive\":" + String(isNightPreviewActive() ? "true" : "false") + ",";
  json += "\"weatherLabel\":\"" + jsonEscape(cfg_->weatherLabel) + "\",";
  json += "\"weatherLat\":" + String(cfg_->weatherLat, 4) + ",";
  json += "\"weatherLon\":" + String(cfg_->weatherLon, 4) + ",";
  json += "\"wifiSsid\":\"" + jsonEscape(cfg_->wifiSsid) + "\",";
  json += "\"wifiError\":\"" + jsonEscape(wifiMgr_->lastError()) + "\"";
  json += "}";

  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", json);
}

void WebPortal::handleWifiScan() {
  if (!enforceLanSecurity(false)) return;
  int n = WiFi.scanNetworks(false, false);
  String json = "[";
  for (int i = 0; i < n; ++i) {
    if (i > 0) json += ",";
    json += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  json += "]";
  WiFi.scanDelete();
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", json);
}

void WebPortal::handleConfigPost() {
  if (!enforceLanSecurity(true)) return;

  bool tzChanged = false;
  if (server_.hasArg("tzIana") && server_.hasArg("tzPosix")) {
    String newIana = server_.arg("tzIana");
    String newPosix = server_.arg("tzPosix");
    if (newIana.length() > 0 && newPosix.length() > 0 && newPosix.length() < 64) {
      if (newPosix != cfg_->tzPosix) tzChanged = true;
      cfg_->tzIana = newIana;
      cfg_->tzPosix = newPosix;
    }
  }
  if (server_.hasArg("time24h")) cfg_->time24h = (server_.arg("time24h") == "1");
  if (server_.hasArg("leadingZero")) cfg_->leadingZero = (server_.arg("leadingZero") == "1");
  if (server_.hasArg("dateMonthFirst")) cfg_->dateMonthFirst = (server_.arg("dateMonthFirst") == "1");
  if (server_.hasArg("showWeekdayBar")) cfg_->showWeekdayBar = (server_.arg("showWeekdayBar") == "1");
  if (server_.hasArg("sundayFirstDay")) cfg_->sundayFirstDay = (server_.arg("sundayFirstDay") == "1");
  if (server_.hasArg("ntpServer")) {
    String srv = server_.arg("ntpServer");
    srv.trim();
    if (srv.length() > 0 && srv.length() < 64 && srv != cfg_->ntpServer) {
      cfg_->ntpServer = srv;
      tzChanged = true;
    }
  }
  if (server_.hasArg("tempFahrenheit")) cfg_->tempFahrenheit = (server_.arg("tempFahrenheit") == "1");
  if (server_.hasArg("tempOffsetC")) {
    float off = server_.arg("tempOffsetC").toFloat();
    if (off >= -15.0f && off <= 15.0f) cfg_->tempOffsetC = off;
  }
  if (server_.hasArg("brightness")) {
    int br = server_.arg("brightness").toInt();
    if (br < 1) br = 1;
    if (br > 120) br = 120;
    cfg_->brightness = static_cast<uint8_t>(br);
  }
  if (server_.hasArg("autoBrightness")) cfg_->autoBrightness = (server_.arg("autoBrightness") == "1");
  if (server_.hasArg("timePageDurationSec")) {
    int ts = server_.arg("timePageDurationSec").toInt();
    if (ts < 0) ts = 0;
    if (ts > 300) ts = 300;
    cfg_->timePageDurationSec = static_cast<uint16_t>(ts);
  }
  if (server_.hasArg("pageDurationSec")) {
    int ps = server_.arg("pageDurationSec").toInt();
    if (ps < 0) ps = 0;
    if (ps > 120) ps = 120;
    cfg_->pageDurationSec = static_cast<uint16_t>(ps);
  }
  if (server_.hasArg("showTimePage")) cfg_->showTimePage = (server_.arg("showTimePage") == "1");
  if (server_.hasArg("showDatePage")) cfg_->showDatePage = (server_.arg("showDatePage") == "1");
  if (server_.hasArg("showWeatherPage")) cfg_->showWeatherPage = (server_.arg("showWeatherPage") == "1");
  if (server_.hasArg("showIndoorPage")) cfg_->showIndoorPage = (server_.arg("showIndoorPage") == "1");
  if (server_.hasArg("showBirthdayPage")) cfg_->showBirthdayPage = (server_.arg("showBirthdayPage") == "1");

  if (server_.hasArg("nightShowSheep")) cfg_->nightShowSheep = (server_.arg("nightShowSheep") == "1");
  if (server_.hasArg("nightShowTime")) cfg_->nightShowTime = (server_.arg("nightShowTime") == "1");
  if (server_.hasArg("nightShowWeather")) cfg_->nightShowWeather = (server_.arg("nightShowWeather") == "1");
  if (server_.hasArg("nightShowDate")) cfg_->nightShowDate = (server_.arg("nightShowDate") == "1");
  if (server_.hasArg("nightShowIndoor")) cfg_->nightShowIndoor = (server_.arg("nightShowIndoor") == "1");
  if (server_.hasArg("nightShowBirthday")) cfg_->nightShowBirthday = (server_.arg("nightShowBirthday") == "1");

  if (server_.hasArg("birthdayMonth")) {
    int m = server_.arg("birthdayMonth").toInt();
    if (m >= 0 && m <= 12) cfg_->birthdayMonth = static_cast<uint8_t>(m);
  }
  if (server_.hasArg("birthdayDay")) {
    int d = server_.arg("birthdayDay").toInt();
    if (d >= 0 && d <= 31) cfg_->birthdayDay = static_cast<uint8_t>(d);
  }

  bool weatherChanged = false;
  if (server_.hasArg("weatherLabel")) {
    String lbl = server_.arg("weatherLabel");
    lbl.trim();
    if (lbl.length() <= 48) cfg_->weatherLabel = lbl;
  }
  if (server_.hasArg("weatherLat")) {
    float lat = server_.arg("weatherLat").toFloat();
    if (lat >= -90.0f && lat <= 90.0f && fabsf(lat - cfg_->weatherLat) > 0.0001f) {
      cfg_->weatherLat = lat;
      weatherChanged = true;
    }
  }
  if (server_.hasArg("weatherLon")) {
    float lon = server_.arg("weatherLon").toFloat();
    if (lon >= -180.0f && lon <= 180.0f && fabsf(lon - cfg_->weatherLon) > 0.0001f) {
      cfg_->weatherLon = lon;
      weatherChanged = true;
    }
  }

  if (server_.hasArg("nightModeEnabled")) cfg_->nightModeEnabled = (server_.arg("nightModeEnabled") == "1");
  if (server_.hasArg("nightStartMin")) {
    int m = server_.arg("nightStartMin").toInt();
    if (m >= 0 && m < 1440) cfg_->nightStartMin = static_cast<uint16_t>(m);
  }
  if (server_.hasArg("nightEndMin")) {
    int m = server_.arg("nightEndMin").toInt();
    if (m >= 0 && m < 1440) cfg_->nightEndMin = static_cast<uint16_t>(m);
  }
  if (server_.hasArg("nightBrightness")) {
    int nb = server_.arg("nightBrightness").toInt();
    if (nb < 1) nb = 1;
    if (nb > 60) nb = 60;
    cfg_->nightBrightness = static_cast<uint8_t>(nb);
  }

  store_->save(*cfg_);
  timeMgr_->applyTimezone(cfg_->tzPosix);
  if (tzChanged && wifiMgr_->isStaConnected()) {
    timeMgr_->startNtp(*cfg_);
  }
  if (weatherChanged && weather_) {
    weather_->requestImmediateRefresh();
  }

  Serial.printf("[WEB] Saved config: tz=%s (%s), 24h=%d, unit=%s, wx=%.4f,%.4f\n",
                cfg_->tzIana.c_str(), cfg_->tzPosix.c_str(),
                cfg_->time24h ? 1 : 0, cfg_->tempFahrenheit ? "F" : "C",
                cfg_->weatherLat, cfg_->weatherLon);
  server_.send(200, "text/plain", "Settings saved and applied.");
}

void WebPortal::handleWeatherRefresh() {
  if (!enforceLanSecurity(true)) return;
  if (!weather_ || !wifiMgr_->isStaConnected()) {
    server_.send(503, "text/plain", "Wi-Fi not connected.");
    return;
  }
  if (weather_->fetchNow(*cfg_)) {
    server_.send(200, "text/plain", "Outdoor weather refreshed.");
  } else {
    server_.send(502, "text/plain", "Weather refresh failed: " + weather_->reading().lastError);
  }
}

void WebPortal::handleNightPreview() {
  if (!enforceLanSecurity(true)) return;
  nightPreviewUntilMs_ = millis() + 30000UL;
  Serial.println("[WEB] Night mode preview started for 30s");
  server_.send(200, "text/plain", "Previewing Night Mode (Sheep Time + night pages) for 30 seconds!");
}

void WebPortal::handleWifiPost() {
  if (!enforceLanSecurity(true)) return;
  if (!server_.hasArg("ssid")) {
    server_.send(400, "text/plain", "Missing SSID");
    return;
  }
  String ssid = server_.arg("ssid");
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32) {
    server_.send(400, "text/plain", "Invalid SSID");
    return;
  }
  cfg_->wifiSsid = ssid;
  if (server_.hasArg("pass") && server_.arg("pass").length() > 0) {
    cfg_->wifiPass = server_.arg("pass");
  }
  store_->save(*cfg_);
  server_.send(200, "text/plain", "Wi-Fi saved. Connecting to '" + ssid + "' — open http://tickedoff.local once connected.");
  delay(300);
  wifiMgr_->reconnect(*cfg_);
}

void WebPortal::handleOtaUpload() {
  HTTPUpload& upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    otaError_ = false;
    if (!enforceLanSecurity(true)) {
      otaError_ = true;
      return;
    }
    Serial.printf("[OTA] Receiving firmware: %s\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
      otaError_ = true;
    }
  } else if (upload.status == UPLOAD_FILE_WRITE && !otaError_) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
      otaError_ = true;
    }
  } else if (upload.status == UPLOAD_FILE_END && !otaError_) {
    if (Update.end(true)) {
      Serial.printf("[OTA] Success: %u bytes written\n", upload.totalSize);
    } else {
      Update.printError(Serial);
      otaError_ = true;
    }
  }
}

void WebPortal::handleOtaDone() {
  if (otaError_ || Update.hasError()) {
    server_.send(500, "text/plain", "OTA update failed. Check serial log.");
    return;
  }
  server_.send(200, "text/plain", "OTA update succeeded! Rebooting clock...");
  pendingReboot_ = true;
  rebootAtMs_ = millis() + 1000UL;
}

} // namespace tickedoff
