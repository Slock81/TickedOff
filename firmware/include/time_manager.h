#pragma once

#include "config_store.h"
#include "rtc_ds1307.h"

#include <time.h>

namespace tickedoff {

enum class TimeSyncState : uint8_t {
  UNSYNCED = 0,
  RTC_FALLBACK = 1,
  NTP_SYNCED = 2,
};

class TimeManager {
public:
  void begin(const AppConfig& cfg, RtcDs1307& rtc);
  void applyTimezone(const String& tzPosix);
  void startNtp(const AppConfig& cfg);
  void onNtpSynced(time_t nowUtc);

  bool getLocalTime(struct tm& outTm) const;
  bool getUtcTime(struct tm& outTm) const;
  bool isTimeValid() const;

  TimeSyncState syncState() const { return syncState_; }
  const char* syncStateStr() const;
  time_t lastSyncEpoch() const { return lastSyncEpoch_; }

private:
  RtcDs1307* rtc_ = nullptr;
  TimeSyncState syncState_ = TimeSyncState::UNSYNCED;
  time_t lastSyncEpoch_ = 0;
};

} // namespace tickedoff
