#pragma once

#include <stdint.h>
#include <time.h>

namespace tickedoff {

class RtcDs1307 {
public:
  bool begin();
  bool readUtc(time_t& outEpoch);
  bool writeUtc(time_t epoch);
  bool isRunning() const { return running_; }

private:
  bool running_ = false;
  static uint8_t bcdToDec(uint8_t b);
  static uint8_t decToBcd(uint8_t d);
};

} // namespace tickedoff
