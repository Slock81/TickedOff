#pragma once

#include "config_store.h"
#include "time_manager.h"

#include <DNSServer.h>
#include <WiFi.h>

namespace tickedoff {

enum class WifiModeState : uint8_t {
  IDLE = 0,
  CONNECTING_STA = 1,
  CONNECTED_STA = 2,
  SETUP_AP = 3,
};

class WifiManager {
public:
  void begin(const AppConfig& cfg, TimeManager& timeMgr);
  void loop(const AppConfig& cfg);
  void reconnect(const AppConfig& cfg);
  void startSetupAp();

  WifiModeState state() const { return state_; }
  bool isStaConnected() const { return state_ == WifiModeState::CONNECTED_STA && WiFi.status() == WL_CONNECTED; }
  bool isApActive() const { return state_ == WifiModeState::SETUP_AP; }
  String ipString() const;
  int rssi() const { return isStaConnected() ? WiFi.RSSI() : 0; }
  const String& lastError() const { return lastError_; }
  void setLastDisconnectReason(uint8_t reason);

private:
  TimeManager* timeMgr_ = nullptr;
  DNSServer dnsServer_;
  WifiModeState state_ = WifiModeState::IDLE;
  unsigned long stateStartMs_ = 0;
  unsigned long lastRetryMs_ = 0;
  bool mdnsStarted_ = false;
  bool ntpStarted_ = false;
  String lastError_ = "";

  void startStaConnect(const AppConfig& cfg);
  void stopSetupAp();
};

} // namespace tickedoff
