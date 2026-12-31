#pragma once

#include "config_store.h"
#include "sensor_sht3x.h"
#include "time_manager.h"
#include "weather_client.h"
#include "wifi_manager.h"

#include <WebServer.h>

namespace tickedoff {

class WebPortal {
public:
  void begin(AppConfig& cfg,
             ConfigStore& store,
             TimeManager& timeMgr,
             WifiManager& wifiMgr,
             WeatherClient& weather,
             const IndoorReading& indoor);
  void loop();
  bool isNightPreviewActive() const;

private:
  WebServer server_{80};
  AppConfig* cfg_ = nullptr;
  ConfigStore* store_ = nullptr;
  TimeManager* timeMgr_ = nullptr;
  WifiManager* wifiMgr_ = nullptr;
  WeatherClient* weather_ = nullptr;
  const IndoorReading* indoor_ = nullptr;

  bool otaError_ = false;
  bool pendingReboot_ = false;
  unsigned long rebootAtMs_ = 0;
  unsigned long nightPreviewUntilMs_ = 0;

  // Security guards (LAN-only, same-subnet, DNS-rebinding & CSRF checks)
  bool enforceLanSecurity(bool isPost);
  bool isPrivateLanIp(IPAddress ip) const;
  bool isAllowedHostHeader(const String& host) const;

  void handleRoot();
  void handleStatus();
  void handleWifiScan();
  void handleConfigPost();
  void handleWeatherRefresh();
  void handleNightPreview();
  void handleWifiPost();
  void handleOtaUpload();
  void handleOtaDone();
  void handleNotFound();
};

} // namespace tickedoff
