#include "time_manager.h"

#include <Arduino.h>
#include <esp_sntp.h>
#include <sys/time.h>

namespace tickedoff {

static TimeManager* gTimeManagerInstance = nullptr;

static void sntpSyncCallback(struct timeval* tv) {
  if (gTimeManagerInstance && tv) {
    gTimeManagerInstance->onNtpSynced(tv->tv_sec);
  }
}

void TimeManager::begin(const AppConfig& cfg, RtcDs1307& rtc) {
  rtc_ = &rtc;
  gTimeManagerInstance = this;

  applyTimezone(cfg.tzPosix);

  time_t rtcUtc = 0;
  if (rtc_->begin() && rtc_->readUtc(rtcUtc) && rtcUtc > 1700000000L) {
    struct timeval tv;
    tv.tv_sec = rtcUtc;
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    syncState_ = TimeSyncState::RTC_FALLBACK;
    Serial.printf("[TIME] Seeded system clock from DS1307 UTC=%ld\n", static_cast<long>(rtcUtc));
  } else {
    syncState_ = TimeSyncState::UNSYNCED;
    Serial.println("[TIME] DS1307 not valid/running; waiting for NTP sync.");
  }
}

void TimeManager::applyTimezone(const String& tzPosix) {
  const char* tz = tzPosix.length() > 0 ? tzPosix.c_str() : "UTC0";
  setenv("TZ", tz, 1);
  tzset();
}

void TimeManager::startNtp(const AppConfig& cfg) {
  sntp_set_time_sync_notification_cb(sntpSyncCallback);
  const char* srv1 = cfg.ntpServer.length() > 0 ? cfg.ntpServer.c_str() : "pool.ntp.org";
  const char* tz = cfg.tzPosix.length() > 0 ? cfg.tzPosix.c_str() : "UTC0";
  configTzTime(tz, srv1, "time.nist.gov");
  Serial.printf("[TIME] Started SNTP (server=%s, tz=%s)\n", srv1, tz);
}

void TimeManager::onNtpSynced(time_t nowUtc) {
  syncState_ = TimeSyncState::NTP_SYNCED;
  lastSyncEpoch_ = nowUtc;
  if (rtc_) {
    rtc_->writeUtc(nowUtc);
  }
  Serial.printf("[TIME] NTP synced UTC=%ld (DS1307 updated)\n", static_cast<long>(nowUtc));
}

bool TimeManager::isTimeValid() const {
  return time(nullptr) > 1700000000L;
}

bool TimeManager::getLocalTime(struct tm& outTm) const {
  time_t now = time(nullptr);
  if (now <= 1700000000L) {
    return false;
  }
  localtime_r(&now, &outTm);
  return true;
}

bool TimeManager::getUtcTime(struct tm& outTm) const {
  time_t now = time(nullptr);
  if (now <= 1700000000L) {
    return false;
  }
  gmtime_r(&now, &outTm);
  return true;
}

const char* TimeManager::syncStateStr() const {
  switch (syncState_) {
    case TimeSyncState::NTP_SYNCED:
      return "NTP Synced";
    case TimeSyncState::RTC_FALLBACK:
      return "RTC Fallback";
    default:
      return "Unsynced";
  }
}

} // namespace tickedoff
