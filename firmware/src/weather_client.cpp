#include "weather_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <math.h>
#include <stdlib.h>

namespace tickedoff {

static constexpr unsigned long WEATHER_REFRESH_MS = 15UL * 60UL * 1000UL; // 15 minutes
static constexpr unsigned long WEATHER_RETRY_MS = 60UL * 1000UL;          // 1 minute on error

bool WeatherClient::isConfigured(const AppConfig& cfg) const {
  return cfg.weatherLabel.length() > 0 || fabsf(cfg.weatherLat) > 0.0001f || fabsf(cfg.weatherLon) > 0.0001f;
}

const char* WeatherClient::wmoToText(int code) {
  if (code == 0) return "Clear";
  if (code == 1 || code == 2) return "Partly Cloudy";
  if (code == 3) return "Cloudy";
  if (code == 45 || code == 48) return "Fog";
  if (code >= 51 && code <= 57) return "Drizzle";
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return "Rain";
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "Snow";
  if (code >= 95) return "Storm";
  return "Unknown";
}

// Extract numeric value after `"key":` within a JSON substring
static bool extractJsonNumber(const String& json, int startPos, const char* key, float& outVal) {
  String pat = String("\"") + key + "\":";
  int idx = json.indexOf(pat, startPos);
  if (idx < 0) return false;
  idx += pat.length();
  while (idx < static_cast<int>(json.length()) && (json[idx] == ' ' || json[idx] == '\t')) ++idx;
  char* endPtr = nullptr;
  const char* cstr = json.c_str() + idx;
  float v = strtof(cstr, &endPtr);
  if (endPtr == cstr) return false;
  outVal = v;
  return true;
}

bool WeatherClient::fetchNow(const AppConfig& cfg) {
  lastAttemptMs_ = millis();
  forceRefresh_ = false;

  if (!isConfigured(cfg)) {
    reading_.lastError = "Location not configured";
    return false;
  }

  char url[192];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code,is_day",
           cfg.weatherLat, cfg.weatherLon);

  WiFiClientSecure client;
  client.setInsecure(); // Public read-only Open-Meteo API; avoids root-CA expiry breakage
  HTTPClient http;
  http.setTimeout(6000);
  if (!http.begin(client, url)) {
    reading_.lastError = "HTTP init failed";
    Serial.println("[WX] HTTP begin failed");
    return false;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    reading_.lastError = "HTTP " + String(code);
    Serial.printf("[WX] Open-Meteo GET failed: HTTP %d\n", code);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  int curPos = payload.indexOf("\"current\":{");
  if (curPos < 0) {
    reading_.lastError = "Parse error (no current block)";
    Serial.println("[WX] Parse error: missing current block");
    return false;
  }

  float tempC = 0.0f;
  float wmoF = 0.0f;
  float isDayF = 1.0f;
  if (!extractJsonNumber(payload, curPos, "temperature_2m", tempC) ||
      !extractJsonNumber(payload, curPos, "weather_code", wmoF)) {
    reading_.lastError = "Parse error (fields missing)";
    Serial.println("[WX] Parse error: missing temperature_2m or weather_code");
    return false;
  }
  extractJsonNumber(payload, curPos, "is_day", isDayF);

  reading_.valid = true;
  reading_.tempC = tempC;
  reading_.wmoCode = static_cast<int>(lroundf(wmoF));
  reading_.isDay = (isDayF >= 0.5f);
  reading_.lastFetchEpoch = time(nullptr);
  reading_.lastError = "";

  Serial.printf("[WX] Open-Meteo OK: %.1f C | WMO=%d (%s) | day=%d\n",
                reading_.tempC, reading_.wmoCode, wmoToText(reading_.wmoCode), reading_.isDay ? 1 : 0);
  return true;
}

void WeatherClient::loop(const AppConfig& cfg, bool wifiConnected) {
  if (!wifiConnected || !isConfigured(cfg)) {
    return;
  }
  unsigned long now = millis();
  unsigned long interval = reading_.valid ? WEATHER_REFRESH_MS : WEATHER_RETRY_MS;
  if (forceRefresh_ || lastAttemptMs_ == 0 || (now - lastAttemptMs_) >= interval) {
    fetchNow(cfg);
  }
}

} // namespace tickedoff
