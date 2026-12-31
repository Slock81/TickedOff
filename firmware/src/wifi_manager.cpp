#include "wifi_manager.h"

#include <Arduino.h>
#include <ESPmDNS.h>

namespace tickedoff {

static constexpr const char* SETUP_AP_SSID = "TickedOff-Setup";
static constexpr unsigned long STA_CONNECT_TIMEOUT_MS = 20000UL;
static constexpr unsigned long STA_RETRY_INTERVAL_MS = 60000UL;

static WifiManager* gWifiMgrInstance = nullptr;

static const char* disconnectReasonToStr(uint8_t reason) {
  switch (reason) {
    case 2:
    case 15:
    case 202:
      return "AUTH_FAIL / WRONG_PASSWORD";
    case 201:
      return "NO_AP_FOUND (check 2.4GHz / SSID)";
    case 203:
      return "ASSOC_FAIL";
    case 204:
      return "HANDSHAKE_TIMEOUT (check password/WPA2)";
    case 205:
      return "CONNECTION_FAIL";
    default:
      return "DISCONNECTED";
  }
}

void WifiManager::setLastDisconnectReason(uint8_t reason) {
  lastError_ = String(disconnectReasonToStr(reason)) + " (code " + String(reason) + ")";
  Serial.printf("[WIFI] STA disconnect reason: %s\n", lastError_.c_str());
}

void WifiManager::begin(const AppConfig& cfg, TimeManager& timeMgr) {
  timeMgr_ = &timeMgr;
  gWifiMgrInstance = this;
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.setHostname("tickedoff");

  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    if (gWifiMgrInstance && event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      gWifiMgrInstance->setLastDisconnectReason(info.wifi_sta_disconnected.reason);
    }
  });

  if (cfg.wifiSsid.length() > 0) {
    startStaConnect(cfg);
  } else {
    startSetupAp();
  }
}

void WifiManager::startStaConnect(const AppConfig& cfg) {
  stopSetupAp();
  lastError_ = "";
  WiFi.disconnect(true, false);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
  state_ = WifiModeState::CONNECTING_STA;
  stateStartMs_ = millis();
  ntpStarted_ = false;
  Serial.printf("[WIFI] Connecting to SSID '%s'...\n", cfg.wifiSsid.c_str());
}

void WifiManager::startSetupAp() {
  WiFi.disconnect(true, false);
  delay(100);
  // Use AP+STA so /api/scan can scan 2.4GHz networks while Setup AP is active
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(SETUP_AP_SSID);
  dnsServer_.start(53, "*", IPAddress(192, 168, 4, 1));
  state_ = WifiModeState::SETUP_AP;
  stateStartMs_ = millis();
  lastRetryMs_ = millis();
  Serial.printf("[WIFI] Setup AP active: SSID='%s' IP=192.168.4.1\n", SETUP_AP_SSID);
}

void WifiManager::stopSetupAp() {
  if (state_ == WifiModeState::SETUP_AP) {
    dnsServer_.stop();
    WiFi.softAPdisconnect(true);
    delay(100);
  }
}

void WifiManager::reconnect(const AppConfig& cfg) {
  if (cfg.wifiSsid.length() > 0) {
    startStaConnect(cfg);
  } else {
    startSetupAp();
  }
}

void WifiManager::loop(const AppConfig& cfg) {
  unsigned long now = millis();

  if (state_ == WifiModeState::CONNECTING_STA) {
    if (WiFi.status() == WL_CONNECTED) {
      state_ = WifiModeState::CONNECTED_STA;
      lastError_ = "";
      Serial.printf("[WIFI] Connected! LAN IP: %s (RSSI %d dBm)\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
      if (!mdnsStarted_) {
        if (MDNS.begin("tickedoff")) {
          MDNS.addService("http", "tcp", 80);
          mdnsStarted_ = true;
          Serial.println("[WIFI] mDNS active: http://tickedoff.local");
        }
      }
      if (!ntpStarted_ && timeMgr_) {
        timeMgr_->startNtp(cfg);
        ntpStarted_ = true;
      }
    } else if ((now - stateStartMs_) >= STA_CONNECT_TIMEOUT_MS) {
      Serial.printf("[WIFI] STA connect timed out (%s); starting temporary Setup AP.\n",
                    lastError_.length() ? lastError_.c_str() : "timeout");
      startSetupAp();
    }
  } else if (state_ == WifiModeState::CONNECTED_STA) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[WIFI] Connection lost; retrying STA...");
      startStaConnect(cfg);
    }
  } else if (state_ == WifiModeState::SETUP_AP) {
    dnsServer_.processNextRequest();
    if (cfg.wifiSsid.length() > 0 && (now - lastRetryMs_) >= STA_RETRY_INTERVAL_MS) {
      lastRetryMs_ = now;
      Serial.println("[WIFI] Retrying saved Wi-Fi SSID...");
      startStaConnect(cfg);
    }
  }
}

String WifiManager::ipString() const {
  if (isStaConnected()) {
    return WiFi.localIP().toString();
  }
  if (isApActive()) {
    return WiFi.softAPIP().toString();
  }
  return "0.0.0.0";
}

} // namespace tickedoff
