#include "sensor_sht3x.h"
#include "board_tc001.h"

#include <Arduino.h>
#include <Wire.h>

namespace tickedoff {

uint8_t SensorSht3x::crc8(const uint8_t* data, size_t len) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31) : static_cast<uint8_t>(crc << 1);
    }
  }
  return crc;
}

bool SensorSht3x::read(IndoorReading& out, float tempOffsetC) {
  out.valid = false;
  Wire.beginTransmission(tc001::I2C_ADDR_SHT3X);
  Wire.write(0x24);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) {
    return false;
  }
  delay(20);
  if (Wire.requestFrom(tc001::I2C_ADDR_SHT3X, static_cast<uint8_t>(6)) != 6) {
    return false;
  }
  uint8_t buf[6];
  for (int i = 0; i < 6; ++i) buf[i] = Wire.read();

  if (crc8(&buf[0], 2) != buf[2] || crc8(&buf[3], 2) != buf[5]) {
    return false;
  }

  uint16_t rawT = (static_cast<uint16_t>(buf[0]) << 8) | buf[1];
  uint16_t rawRH = (static_cast<uint16_t>(buf[3]) << 8) | buf[4];

  out.tempC = (-45.0f + 175.0f * (static_cast<float>(rawT) / 65535.0f)) + tempOffsetC;
  out.humidityPct = 100.0f * (static_cast<float>(rawRH) / 65535.0f);
  out.valid = true;
  return true;
}

} // namespace tickedoff
