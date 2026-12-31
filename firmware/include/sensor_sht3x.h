#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tickedoff {

struct IndoorReading {
  bool valid = false;
  float tempC = 0.0f;
  float humidityPct = 0.0f;
};

class SensorSht3x {
public:
  bool read(IndoorReading& out, float tempOffsetC = 0.0f);

private:
  static uint8_t crc8(const uint8_t* data, size_t len);
};

} // namespace tickedoff
