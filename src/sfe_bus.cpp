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
 * @file sfe_bus.cpp
 *
 * Arduino implementation of the UART bus class SfeSerial. See sfe_bus_esp_idf.cpp for ESP-IDF.
 * Based on sfe_bus.cpp from the SparkFun u-blox GNSS v4 library.
 */

#include "sfe_platform.h"

#if defined(SFE_IRIDIUM_ARDUINO) // This file contains the Arduino implementation. See sfe_bus_esp_idf.cpp for ESP-IDF

#include "sfe_bus.h"

namespace SparkFun_Iridium_9604
{

  //////////////////////////////////////////////////////////////////////////////////////////////////
  // Serial (UART)

  SfeSerial::SfeSerial(void) : _serialPort{nullptr}
  {
  }

  bool SfeSerial::init(HardwareSerial &serialPort)
  {
    _serialPort = &serialPort;
    return true;
  }

  uint16_t SfeSerial::available()
  {
    if (!_serialPort)
      return 0;

    int avail = _serialPort->available();
    if (avail < 0)
      return 0;
    if (avail > 0xFFFF)
      return 0xFFFF;
    return (uint16_t)avail;
  }

  size_t SfeSerial::writeBytes(const uint8_t *dataToWrite, size_t length)
  {
    if (!_serialPort)
      return 0;

    if ((dataToWrite == nullptr) || (length == 0))
      return 0;

    return _serialPort->write(dataToWrite, length);
  }

  size_t SfeSerial::readBytes(uint8_t *data, size_t length)
  {
    if (!_serialPort)
      return 0;

    if ((data == nullptr) || (length == 0))
      return 0;

    // Only read what is available - do not wait for the Stream timeout
    size_t bytesRead = 0;
    while ((bytesRead < length) && (_serialPort->available() > 0))
    {
      int c = _serialPort->read();
      if (c < 0)
        break;
      data[bytesRead++] = (uint8_t)c;
    }
    return bytesRead;
  }

  bool SfeSerial::setBaudRate(unsigned long baud)
  {
    if (!_serialPort)
      return false;

#if defined(ARDUINO_ARCH_ESP32)
    // On ESP32, end() followed by begin(baud) can lose a custom pin selection.
    // If the port is already running (begun by the user or by us), just update the baud rate.
    if (_serialPort->baudRate() == 0)
      _serialPort->begin(baud);
    else
      _serialPort->updateBaudRate(baud);
#else
    _serialPort->end();
    _serialPort->begin(baud);
#endif

    return true;
  }

} // namespace SparkFun_Iridium_9604

#endif // SFE_IRIDIUM_ARDUINO
