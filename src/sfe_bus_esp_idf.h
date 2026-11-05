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
 * @file sfe_bus_esp_idf.h
 *
 * Native ESP-IDF implementation of the UART bus class (SfeSerial) and of the debug output ports
 * (SfeOutput, SfePrint). Based on sfe_bus_esp_idf.h from the SparkFun u-blox GNSS v4 library.
 *
 * Included by sfe_bus.h when building as an ESP-IDF component (SFE_IRIDIUM_ESP_IDF). Do not include
 * directly. The Arduino equivalents are in sfe_bus.h / sfe_bus.cpp.
 *
 * The user creates and owns the UART (uart_driver_install(), uart_param_config(), uart_set_pin()).
 * SfeSerial attaches the Iridium 9604 to that UART.
 */

#pragma once

#include "sfe_platform.h"

#if defined(SFE_IRIDIUM_ESP_IDF)

#include "sdkconfig.h"
#include "driver/uart.h"

namespace SparkFun_Iridium_9604
{

  /**
   * @brief SfeSerial: UART, using the ESP-IDF uart driver.
   */
  class SfeSerial : public IridiumDeviceBus
  {
  public:
    SfeSerial(void);

    /**
     * @brief Use a UART port configured by the user.
     *
     * The user must first call uart_driver_install() (with an RX buffer of at least 2048 bytes -
     * 4096 is recommended if NMEA URCs are enabled), uart_param_config() and uart_set_pin().
     * Any stale RX data is discarded.
     *
     * @param port The UART port (e.g. UART_NUM_1).
     * @return true on success.
     */
    bool init(uart_port_t port);

    bool ping() { return false; }
    uint16_t available();
    size_t writeBytes(const uint8_t *data, size_t length);
    size_t readBytes(uint8_t *data, size_t length);
    bool setBaudRate(unsigned long baud);

  private:
    uart_port_t _port;
    bool _initialized;
  };

  /**
   * @brief SfeOutput: the ESP-IDF equivalent of the Arduino Print class. It is the destination for debug
   * messages (enableDebugging, enableAtDebugging).
   * Derive your own class from SfeOutput to send the data anywhere you like (a file, a socket, a queue).
   */
  class SfeOutput
  {
  public:
    virtual ~SfeOutput() {}
    virtual size_t write(const uint8_t *buffer, size_t length) = 0;
  };

  /**
   * @brief Output to stdout - the ESP-IDF console (UART0 or USB Serial/JTAG)
   */
  class SfeStdoutOutput : public SfeOutput
  {
  public:
    size_t write(const uint8_t *buffer, size_t length);
  };

  /**
   * @brief Output to a UART. The UART driver must already be installed.
   */
  class SfeUartOutput : public SfeOutput
  {
  public:
    SfeUartOutput(uart_port_t port) : _port(port) {}
    size_t write(const uint8_t *buffer, size_t length);

  private:
    uart_port_t _port;
  };

  /**
   * @brief Output to a user callback function
   */
  class SfeCallbackOutput : public SfeOutput
  {
  public:
    typedef void (*callback_t)(const uint8_t *buffer, size_t length, void *userContext);
    SfeCallbackOutput(callback_t callback, void *userContext = nullptr) : _callback(callback), _userContext(userContext) {}
    size_t write(const uint8_t *buffer, size_t length)
    {
      if (_callback != nullptr)
        _callback(buffer, length, _userContext);
      return length;
    }

  private:
    callback_t _callback;
    void *_userContext;
  };

  // The default debug output port
  extern SfeStdoutOutput sfeStdout;

  /**
   * @brief SfePrint: the library's internal print helper. Wraps an SfeOutput and does the formatting.
   */
  class SfePrint
  {
  public:
    SfePrint(void) { _outputPort = nullptr; }

    void init(SfeOutput &outputPort) { _outputPort = &outputPort; }
    inline bool operator==(SfePrint const &other) const { return _outputPort == other._outputPort; }
    inline bool operator!=(SfePrint const &other) const { return !(*this == other); }
    inline bool isSet(void) const { return _outputPort != nullptr; }

    void write(uint8_t c)
    {
      if (_outputPort != nullptr)
        _outputPort->write(&c, 1);
    }
    void write(const uint8_t *buffer, size_t length)
    {
      if ((_outputPort != nullptr) && (buffer != nullptr))
        _outputPort->write(buffer, length);
    }
    void print(const char *c)
    {
      if ((_outputPort != nullptr) && (c != nullptr))
        _outputPort->write((const uint8_t *)c, strlen(c));
    }
    void print(long value, int base = DEC)
    {
      char buf[24];
      if (base == HEX)
        snprintf(buf, sizeof(buf), "%lX", (unsigned long)value);
      else
        snprintf(buf, sizeof(buf), "%ld", value);
      print(buf);
    }
    void print(unsigned long value, int base = DEC)
    {
      char buf[24];
      if (base == HEX)
        snprintf(buf, sizeof(buf), "%lX", value);
      else
        snprintf(buf, sizeof(buf), "%lu", value);
      print(buf);
    }
    void print(int value, int base = DEC) { print((long)value, base); }
    void print(unsigned int value, int base = DEC) { print((unsigned long)value, base); }
    void print(double value, int decimalPlaces)
    {
      char buf[40];
      snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value);
      print(buf);
    }
    void println() { print("\r\n"); }
    void println(const char *c)
    {
      print(c);
      println();
    }

  private:
    SfeOutput *_outputPort;
  };

  // The type used by the public API for debug output ports: enableDebugging() etc.
  typedef SfeOutput sfe_print_t;

} // namespace SparkFun_Iridium_9604

#endif // SFE_IRIDIUM_ESP_IDF
