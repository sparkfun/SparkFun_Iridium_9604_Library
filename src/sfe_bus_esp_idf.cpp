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
 * @file sfe_bus_esp_idf.cpp
 *
 * Native ESP-IDF implementation of the UART bus class SfeSerial and the output ports.
 * Based on sfe_bus_esp_idf.cpp from the SparkFun u-blox GNSS v4 library.
 * See sfe_bus.cpp for the Arduino implementation.
 */

#include "sfe_platform.h"

#if defined(SFE_IRIDIUM_ESP_IDF) // This file contains the ESP-IDF implementation. See sfe_bus.cpp for Arduino

#include "sfe_bus.h"
#include "esp_log.h"

static const char *TAG = "sfe_iridium_bus";

namespace SparkFun_Iridium_9604
{

  SfeStdoutOutput sfeStdout;

  //////////////////////////////////////////////////////////////////////////////////////////////////
  // Serial (UART)

  SfeSerial::SfeSerial(void) : _port{UART_NUM_0}, _initialized{false} // uart_port_t is an enum in ESP-IDF v6 (it was an int in v5)
  {
  }

  bool SfeSerial::init(uart_port_t port)
  {
    if (!uart_is_driver_installed(port))
    {
      ESP_LOGE(TAG, "UART%d: uart_driver_install() has not been called", (int)port);
      return false;
    }

    _port = port;
    _initialized = true;

    // Get rid of any stale serial data already in the processor's RX buffer
    uart_flush_input(_port);

    return true;
  }

  uint16_t SfeSerial::available()
  {
    if (!_initialized)
      return 0;

    size_t len = 0;
    if (uart_get_buffered_data_len(_port, &len) != ESP_OK)
      return 0;

    return (len > 0xFFFF) ? 0xFFFF : (uint16_t)len;
  }

  size_t SfeSerial::writeBytes(const uint8_t *data, size_t length)
  {
    if ((!_initialized) || (data == nullptr) || (length == 0))
      return 0;

    int written = uart_write_bytes(_port, (const void *)data, length);
    return (written < 0) ? 0 : (size_t)written;
  }

  size_t SfeSerial::readBytes(uint8_t *data, size_t length)
  {
    if ((!_initialized) || (data == nullptr) || (length == 0))
      return 0;

    // The library only reads bytes it knows are available, so don't wait
    int bytesRead = uart_read_bytes(_port, data, length, 0);
    return (bytesRead < 0) ? 0 : (size_t)bytesRead;
  }

  bool SfeSerial::setBaudRate(unsigned long baud)
  {
    if (!_initialized)
      return false;

    // Wait for any pending TX data to be sent before changing the baud rate
    uart_wait_tx_done(_port, pdMS_TO_TICKS(100));

    return (uart_set_baudrate(_port, (uint32_t)baud) == ESP_OK);
  }

  //////////////////////////////////////////////////////////////////////////////////////////////////
  // Output ports

  size_t SfeStdoutOutput::write(const uint8_t *buffer, size_t length)
  {
    size_t written = fwrite(buffer, 1, length, stdout);
    // stdout is line-buffered. Flush when we see a newline so partial lines appear promptly
    for (size_t i = 0; i < length; i++)
    {
      if (buffer[i] == '\n')
      {
        fflush(stdout);
        break;
      }
    }
    return written;
  }

  size_t SfeUartOutput::write(const uint8_t *buffer, size_t length)
  {
    int written = uart_write_bytes(_port, (const void *)buffer, length);
    return (written < 0) ? 0 : (size_t)written;
  }

} // namespace SparkFun_Iridium_9604

#endif // SFE_IRIDIUM_ESP_IDF
