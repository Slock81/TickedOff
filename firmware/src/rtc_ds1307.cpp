#include "rtc_ds1307.h"
#include "board_tc001.h"

#include <Wire.h>

namespace tickedoff {

uint8_t RtcDs1307::bcdToDec(uint8_t b) {
  return static_cast<uint8_t>(((b >> 4) * 10) + (b & 0x0F));
}

uint8_t RtcDs1307::decToBcd(uint8_t d) {
  return static_cast<uint8_t>(((d / 10) << 4) | (d % 10));
}

// Convert broken-down UTC calendar fields to Unix epoch (no TZ dependency)
static time_t utcToEpoch(int year, int month, int day, int hour, int minute, int second) {
  // Howard Hinnant civil-from-days algorithm
  int y = year - (month <= 2 ? 1 : 0);
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = static_cast<unsigned>(y - era * 400);
  unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  int64_t days = static_cast<int64_t>(era) * 146097 + static_cast<int64_t>(doe) - 719468;
  return static_cast<time_t>(days * 86400LL + hour * 3600LL + minute * 60LL + second);
}

bool RtcDs1307::begin() {
  Wire.beginTransmission(tc001::I2C_ADDR_DS1307);
  if (Wire.endTransmission() != 0) {
    running_ = false;
    return false;
  }
  time_t dummy = 0;
  return readUtc(dummy);
}

bool RtcDs1307::readUtc(time_t& outEpoch) {
  Wire.beginTransmission(tc001::I2C_ADDR_DS1307);
  Wire.write(0x00);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(tc001::I2C_ADDR_DS1307, static_cast<uint8_t>(7)) != 7) {
    return false;
  }

  uint8_t r[7];
  for (int i = 0; i < 7; ++i) r[i] = Wire.read();

  bool chBit = (r[0] & 0x80) != 0;
  running_ = !chBit;

  uint8_t sec = bcdToDec(r[0] & 0x7F);
  uint8_t min = bcdToDec(r[1] & 0x7F);
  uint8_t hour = 0;
  if (r[2] & 0x40) {
    // 12-hour mode
    hour = bcdToDec(r[2] & 0x1F);
    bool pm = (r[2] & 0x20) != 0;
    if (hour == 12) hour = pm ? 12 : 0;
    else if (pm) hour += 12;
  } else {
    hour = bcdToDec(r[2] & 0x3F);
  }
  uint8_t day = bcdToDec(r[4] & 0x3F);
  uint8_t mon = bcdToDec(r[5] & 0x1F);
  uint16_t year = 2000 + bcdToDec(r[6]);

  if (mon < 1 || mon > 12 || day < 1 || day > 31 || hour > 23 || min > 59 || sec > 59) {
    return false;
  }

  outEpoch = utcToEpoch(year, mon, day, hour, min, sec);
  return running_;
}

bool RtcDs1307::writeUtc(time_t epoch) {
  struct tm utcTm;
  gmtime_r(&epoch, &utcTm);
  if (utcTm.tm_year + 1900 < 2000 || utcTm.tm_year + 1900 > 2099) {
    return false;
  }

  Wire.beginTransmission(tc001::I2C_ADDR_DS1307);
  Wire.write(0x00);
  Wire.write(decToBcd(static_cast<uint8_t>(utcTm.tm_sec)) & 0x7F); // CH=0 (clock running)
  Wire.write(decToBcd(static_cast<uint8_t>(utcTm.tm_min)));
  Wire.write(decToBcd(static_cast<uint8_t>(utcTm.tm_hour)) & 0x3F); // 24-hour mode
  Wire.write(static_cast<uint8_t>(utcTm.tm_wday + 1));              // 1..7
  Wire.write(decToBcd(static_cast<uint8_t>(utcTm.tm_mday)));
  Wire.write(decToBcd(static_cast<uint8_t>(utcTm.tm_mon + 1)));
  Wire.write(decToBcd(static_cast<uint8_t>((utcTm.tm_year + 1900) - 2000)));
  bool ok = (Wire.endTransmission() == 0);
  if (ok) running_ = true;
  return ok;
}

} // namespace tickedoff
