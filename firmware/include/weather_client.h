#pragma once

#include "config_store.h"

#include <Arduino.h>
#include <stdint.h>
#include <time.h>

namespace tickedoff {

struct WeatherReading {
  bool valid = false;
  float tempC = 0.0f;
  int wmoCode = 0;
  bool isDay = true;
  time_t lastFetchEpoch = 0;
  String lastError = "";
};

class WeatherClient {
public:
  bool isConfigured(const AppConfig& cfg) const;
  bool fetchNow(const AppConfig& cfg);
  void loop(const AppConfig& cfg, bool wifiConnected);
  void requestImmediateRefresh() { forceRefresh_ = true; }

  const WeatherReading& reading() const { return reading_; }
  static const char* wmoToText(int code);

private:
  WeatherReading reading_;
  unsigned long lastAttemptMs_ = 0;
  bool forceRefresh_ = true;
};

} // namespace tickedoff
