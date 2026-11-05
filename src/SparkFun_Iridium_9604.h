/**
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Please see LICENSE.md for more details
 *
 * https://github.com/sparkfun/SparkFun_Iridium_9604_Library
 *
 * @file SparkFun_Iridium_9604.h
 *
 * The SparkFun Iridium 9604 Library: for the Iridium 9604 Hybrid LTE-M Cellular + Iridium Satellite (SBD)
 * + GNSS IoT module - as used on the SparkFun RockBLOCK 9604 Shield.
 *
 * This library builds both as an Arduino Library and as an Espressif ESP-IDF Component.
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020 - which
 * was based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 * Restructured following the SparkFun u-blox GNSS v4 library.
 * Iridium 9604 rework by Claude, directed by Paul Clark @ SparkFun Electronics, November 2026.
 *
 * SparkFun sells these at its website: www.sparkfun.com
 * Do you like this library? Help support SparkFun. Buy a board!
 *
 * Usage (Arduino):
 *
 * @code
 *   #include <SparkFun_Iridium_9604.h>
 *   SFE_IRIDIUM_9604 myModule;               // Or: SFE_IRIDIUM_9604 myModule(powerPin);
 *   myModule.begin(Serial1, 115200);
 * @endcode
 *
 * Usage (ESP-IDF):
 *
 * @code
 *   #include "SparkFun_Iridium_9604.h"
 *   SFE_IRIDIUM_9604 myModule;
 *   // uart_driver_install(), uart_param_config(), uart_set_pin() first
 *   myModule.begin(UART_NUM_1, 115200);
 * @endcode
 *
 * Several types (nmeaMessage, nmeaCallbackDataCommon_t, SfeIPAddress, SfeOutput, ...) are inside
 * namespace SparkFun_Iridium_9604. Add "using namespace SparkFun_Iridium_9604;" to your code, or use the
 * DevIridium9604 typedefs (e.g. DevIridium9604::nmeaMessage).
 */

#pragma once

#include "sfe_platform.h"
#include "sfe_bus.h"
#include "Iridium_9604.h"

/** @brief The SparkFun Iridium 9604 class. Use this in your code. It adds the begin() methods to DevIridium9604. */
class SFE_IRIDIUM_9604 : public DevIridium9604
{
public:
  /**
   * @brief Construct an SFE_IRIDIUM_9604 object.
   *
   * @param powerPin The GPIO connected to the module's PWR_ON pin, or -1 if not connected.
   * @param resetPin The GPIO connected to the module's RESET_N pin, or -1 if not connected.
   * @param maxInitTries The maximum number of initialization attempts made by begin().
   */
  SFE_IRIDIUM_9604(int powerPin = IRIDIUM_9604_POWER_PIN, int resetPin = IRIDIUM_9604_RESET_PIN, uint8_t maxInitTries = 9)
      : DevIridium9604(powerPin, resetPin, maxInitTries)
  {
  }

#if defined(SFE_IRIDIUM_ARDUINO)

  /**
   * @brief Initialize the module, using a hardware serial port, and ensure it's connected.
   *
   * The library begin()s the serial port at the chosen baud rate. On ESP32, if you need to use
   * non-default pins, call hardSerial.begin(baud, SERIAL_8N1, rxPin, txPin) yourself first - the
   * library will preserve your pin selection.
   *
   * SoftwareSerial is not supported.
   *
   * @param hardSerial The HardwareSerial port connected to the module (e.g. Serial1).
   * @param baud The baud rate. The library will autobaud the module to this rate if required.
   * @return true if the module responded and was initialized.
   */
  bool begin(HardwareSerial &hardSerial, unsigned long baud = 9600)
  {
    _serial.init(hardSerial);
    setCommunicationBus(_serial);
    return DevIridium9604::begin(baud);
  }

#elif defined(SFE_IRIDIUM_ESP_IDF)

  /**
   * @brief Initialize the module, using an ESP-IDF UART, and ensure it's connected.
   *
   * Call uart_driver_install() (RX buffer of at least 2048 bytes; 4096 recommended if NMEA URCs are
   * enabled), uart_param_config() and uart_set_pin() first. The library changes the baud rate with
   * uart_set_baudrate().
   *
   * @param port The UART port connected to the module (e.g. UART_NUM_1).
   * @param baud The baud rate. The library will autobaud the module to this rate if required.
   * @return true if the module responded and was initialized.
   */
  bool begin(uart_port_t port, unsigned long baud = 9600)
  {
    if (!_serial.init(port))
      return false;
    setCommunicationBus(_serial);
    return DevIridium9604::begin(baud);
  }

#endif

private:
  SparkFun_Iridium_9604::SfeSerial _serial;
};
