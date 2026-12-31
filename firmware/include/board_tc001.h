#pragma once

#include <stdint.h>

namespace tc001 {

// ============================================================================
// Verified Ulanzi TC001 Hardware Mapping (Milestone 4, 2026-12-31)
// Target MCU: ESP32-D0WD (rev v1.1), 40 MHz crystal, 4 MB DIO SPI flash (3.3V)
// ============================================================================

// RGB LED Matrix (WS2812B-style, 32x8 = 256 LEDs, GRB color order)
// Origin (0, 0) is top-left when facing the display.
// Wiring is horizontal serpentine:
//   Even rows (0, 2, 4, 6): left -> right  (idx = y * 32 + x)
//   Odd rows  (1, 3, 5, 7): right -> left  (idx = y * 32 + (31 - x))
static constexpr uint8_t PIN_LED_MATRIX = 32;
static constexpr uint8_t MATRIX_WIDTH = 32;
static constexpr uint8_t MATRIX_HEIGHT = 8;
static constexpr uint16_t MATRIX_NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;

inline uint16_t xyToIndex(uint8_t x, uint8_t y) {
  if (x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT) {
    return MATRIX_NUM_LEDS; // Out-of-bounds sentinel
  }
  if ((y & 1u) == 0u) {
    return static_cast<uint16_t>(y) * MATRIX_WIDTH + x;
  }
  return static_cast<uint16_t>(y) * MATRIX_WIDTH + (MATRIX_WIDTH - 1u - x);
}

// Piezo Buzzer (drive LOW at boot to prevent whine)
static constexpr uint8_t PIN_BUZZER = 15;

// Top Tactile Buttons (facing clock, active-LOW with INPUT_PULLUP)
static constexpr uint8_t PIN_BTN_LEFT = 26;
static constexpr uint8_t PIN_BTN_MIDDLE = 27;
static constexpr uint8_t PIN_BTN_RIGHT = 14;

// Analog Inputs (ADC1, 12-bit, ADC_11db attenuation)
// LDR: higher raw/mV value = brighter ambient light
static constexpr uint8_t PIN_ADC_BATTERY = 34;
static constexpr uint8_t PIN_ADC_LDR = 35;

// I2C Bus (100 kHz standard mode verified)
static constexpr uint8_t PIN_I2C_SDA = 21;
static constexpr uint8_t PIN_I2C_SCL = 22;

// Verified I2C Peripheral Addresses
static constexpr uint8_t I2C_ADDR_SHT3X = 0x44;  // SHT30/SHT31 temp & humidity
static constexpr uint8_t I2C_ADDR_DS1307 = 0x68; // DS1307 hardware RTC

} // namespace tc001
