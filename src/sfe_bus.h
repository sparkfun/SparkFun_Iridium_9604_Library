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
 * @file sfe_bus.h
 *
 * The hardware bus abstraction: class IridiumDeviceBus and its Arduino UART implementation SfeSerial.
 * Also the diagnostic print helper SfePrint.
 *
 * Based on sfe_bus.h from the SparkFun u-blox GNSS v4 library (namespace SparkFun_UBLOX_GNSS,
 * class GNSSDeviceBus). The Iridium 9604 is only ever connected via a true (hardware) UART, so only
 * the SfeSerial (UART) class is provided. SoftwareSerial is not supported.
 *
 * The ESP-IDF implementation of these classes is in sfe_bus_esp_idf.h / sfe_bus_esp_idf.cpp.
 */

#pragma once

#include "sfe_platform.h"

namespace SparkFun_Iridium_9604
{

  /**
   * @brief The following abstract class is used as an interface for the platform-specific implementations.
   * It replicates the methods of the GNSS v4 GNSSDeviceBus which are meaningful for a UART, and adds
   * the UART-specific setBaudRate() - the Iridium 9604 library changes the baud rate during
   * initialization (autobaud) and when setBaud() is called.
   */
  class IridiumDeviceBus
  {
  public:
    virtual ~IridiumDeviceBus() {}

    /**
     * @brief Check whether a device is present on this bus.
     *
     * Not applicable for a UART: always returns false. Retained for compatibility with the GNSS v4
     * GNSSDeviceBus interface. Use DevIridium9604::at() to check the module is responding.
     *
     * @return Always false.
     */
    virtual bool ping() = 0;

    /**
     * @brief Get the number of bytes currently available to read from this bus.
     *
     * @return Number of bytes available to read (0 if the bus has not been initialized).
     */
    virtual uint16_t available() = 0;

    /**
     * @brief Write a block of bytes out over this bus.
     *
     * Unlike GNSS v4, the length is a size_t: the Iridium library writes socket, file and MQTT
     * payloads of up to 1024 bytes in a single call.
     *
     * @param data Pointer to the bytes to write.
     * @param length Number of bytes to write.
     * @return The number of bytes actually written (0 on failure).
     */
    virtual size_t writeBytes(const uint8_t *data, size_t length) = 0;

    /**
     * @brief Read a block of bytes in from this bus. Does not wait for data.
     *
     * @param data Buffer to receive the bytes read.
     * @param length Maximum number of bytes to read.
     * @return The number of bytes actually read.
     */
    virtual size_t readBytes(uint8_t *data, size_t length) = 0;

    /**
     * @brief (Re)configure the UART baud rate.
     *
     * Called by the library during begin() (to start the UART at the requested baud rate) and during
     * autobaud / setBaud().
     *
     * @param baud The baud rate.
     * @return true on success.
     */
    virtual bool setBaudRate(unsigned long baud) = 0;
  };

#if defined(SFE_IRIDIUM_ARDUINO)

  /**
   * @brief The SfeSerial device defines behavior for the Serial (UART) implementation based around the
   * HardwareSerial class. This is Arduino specific.
   * HardwareSerial (not Stream, as used by GNSS v4) is needed so that the baud rate can be changed.
   */
  class SfeSerial : public IridiumDeviceBus
  {
  public:
    /**
     * @brief Construct an SfeSerial bus object with no port set yet.
     */
    SfeSerial(void);

    /**
     * @brief Initialize this Serial bus using a caller-supplied HardwareSerial port.
     *
     * Does not begin() the port. That is done by setBaudRate(), which the library calls during
     * begin(). If you need to use non-default pins (e.g. on ESP32), call
     * serialPort.begin(baud, SERIAL_8N1, rxPin, txPin) yourself before calling the library begin():
     * on ESP32 the library will then preserve your pin selection.
     *
     * @param serialPort The HardwareSerial (e.g. Serial1) to use.
     * @return Always true.
     */
    bool init(HardwareSerial &serialPort);

    /** @brief Not applicable to Serial; always returns false. */
    bool ping() { return false; }

    /**
     * @brief Get the number of bytes currently waiting in the serial port's RX buffer.
     *
     * @return Number of bytes available, or 0 if not initialized.
     */
    uint16_t available();

    /**
     * @brief Write a block of bytes out the serial port.
     *
     * @param data Pointer to the bytes to write.
     * @param length Number of bytes to write.
     * @return The number of bytes actually written, or 0 on failure/not initialized/zero length.
     */
    size_t writeBytes(const uint8_t *data, size_t length);

    /**
     * @brief Read a block of bytes from the serial port. Only reads the bytes that are available.
     *
     * @param data Buffer to receive the bytes read.
     * @param length Maximum number of bytes to read.
     * @return The number of bytes actually read, or 0 on failure/not initialized/zero length.
     */
    size_t readBytes(uint8_t *data, size_t length);

    /**
     * @brief (Re)start the serial port at the chosen baud rate.
     *
     * ESP32: the first call begin()s the port if it has not already been started; subsequent calls
     * use updateBaudRate() so that any user pin selection is preserved.
     * Other platforms: end() followed by begin(baud) - as the original SARA-R5 library did.
     *
     * @param baud The baud rate.
     * @return true if the port has been initialized.
     */
    bool setBaudRate(unsigned long baud);

  private:
    HardwareSerial *_serialPort;
  };

  /**
   * @brief The SfePrint device defines behavior for Serial diagnostic prints based around the Print class.
   * This is Arduino specific. Based on GNSS v4 SfePrint, with the extra integer overloads needed by
   * the Iridium library's diagnostics.
   */
  class SfePrint
  {
  public:
    /** @brief Construct an SfePrint with no output port set yet (prints are silently dropped). */
    SfePrint(void) { _outputPort = nullptr; }

    /** @brief Set the Print-derived stream that debug/diagnostic output is sent to. */
    void init(Print &outputPort) { _outputPort = &outputPort; }
    /** @brief Compare two SfePrint objects by their underlying output port pointer. */
    inline bool operator==(SfePrint const &other) const { return _outputPort == other._outputPort; }
    /** @brief Inverse of operator==(). */
    inline bool operator!=(SfePrint const &other) const { return !(*this == other); }
    /** @brief true if an output port has been set. */
    inline bool isSet(void) const { return _outputPort != nullptr; }

    void write(uint8_t c)
    {
      if (_outputPort != nullptr)
        _outputPort->write(c);
    }
    void write(const uint8_t *buffer, size_t length)
    {
      if ((_outputPort != nullptr) && (buffer != nullptr))
        _outputPort->write(buffer, length);
    }
    void print(const char *c)
    {
      if ((_outputPort != nullptr) && (c != nullptr))
        _outputPort->print(c);
    }
    void print(int value, int base = DEC)
    {
      if (_outputPort != nullptr)
        _outputPort->print(value, base);
    }
    void print(unsigned int value, int base = DEC)
    {
      if (_outputPort != nullptr)
        _outputPort->print(value, base);
    }
    void print(long value, int base = DEC)
    {
      if (_outputPort != nullptr)
        _outputPort->print(value, base);
    }
    void print(unsigned long value, int base = DEC)
    {
      if (_outputPort != nullptr)
        _outputPort->print(value, base);
    }
    void print(double value, int decimalPlaces)
    {
      if (_outputPort != nullptr)
        _outputPort->print(value, decimalPlaces);
    }
    void println()
    {
      if (_outputPort != nullptr)
        _outputPort->println();
    }
    void println(const char *c)
    {
      print(c);
      println();
    }

  private:
    Print *_outputPort;
  };

  // The type used by the public API for debug output ports: enableDebugging() etc.
  typedef Print sfe_print_t;

#endif // SFE_IRIDIUM_ARDUINO

} // namespace SparkFun_Iridium_9604

#if defined(SFE_IRIDIUM_ESP_IDF)
// ESP-IDF bus class (SfeSerial), output ports (SfeOutput) and SfePrint
#include "sfe_bus_esp_idf.h"
#endif
