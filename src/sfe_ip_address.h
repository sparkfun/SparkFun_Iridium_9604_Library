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
 * @file sfe_ip_address.h
 *
 * sfe_ip_address_t: the IPv4 address type used by the library API (sockets, ping, HTTP, PDP).
 *
 *   Arduino:  sfe_ip_address_t is the Arduino IPAddress class - unchanged from the original
 *             SARA-R5 library. Arduino users can keep using IPAddress in their callbacks.
 *   ESP-IDF:  sfe_ip_address_t is SfeIPAddress, a minimal IPv4 address class which provides the
 *             subset of the Arduino IPAddress API used by the library and its examples:
 *             SfeIPAddress(a, b, c, d), operator[], operator==, toString().
 */

#pragma once

#include "sfe_platform.h"

#if defined(SFE_IRIDIUM_ARDUINO)

#include <IPAddress.h>

namespace SparkFun_Iridium_9604
{
  typedef IPAddress sfe_ip_address_t;
} // namespace SparkFun_Iridium_9604

#elif defined(SFE_IRIDIUM_ESP_IDF)

namespace SparkFun_Iridium_9604
{
  class SfeIPAddress
  {
  public:
    SfeIPAddress(void)
    {
      _address[0] = _address[1] = _address[2] = _address[3] = 0;
    }
    SfeIPAddress(uint8_t first, uint8_t second, uint8_t third, uint8_t fourth)
    {
      _address[0] = first;
      _address[1] = second;
      _address[2] = third;
      _address[3] = fourth;
    }

    uint8_t operator[](int index) const { return _address[index & 3]; }
    uint8_t &operator[](int index) { return _address[index & 3]; }

    bool operator==(const SfeIPAddress &other) const
    {
      return (_address[0] == other._address[0]) && (_address[1] == other._address[1]) &&
             (_address[2] == other._address[2]) && (_address[3] == other._address[3]);
    }
    bool operator!=(const SfeIPAddress &other) const { return !(*this == other); }

    // Dotted-decimal: "192.168.0.1"
    std::string toString(void) const
    {
      char buf[16];
      snprintf(buf, sizeof(buf), "%u.%u.%u.%u", _address[0], _address[1], _address[2], _address[3]);
      return std::string(buf);
    }

  private:
    uint8_t _address[4];
  };

  typedef SfeIPAddress sfe_ip_address_t;
} // namespace SparkFun_Iridium_9604

#endif
