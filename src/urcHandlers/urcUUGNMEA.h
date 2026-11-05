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
 * @file urcUUGNMEA.h
 *
 * URC handler for +UUGNMEA: - GNSS NMEA message
 *
 * New for the Iridium 9604. AT+UGNMEA=\<tag\>,\<rate\>,2 enables the URC for a given NMEA message.
 * The URC is: +UUGNMEA: "$GNGGA,172823.00,4542.83630,N,01344.42004,E,1,08,1.76,274.9,M,43.5,M,,*44"
 * The NMEA sentence is passed to DevIridium9604::processNMEA() which validates the checksum and
 * stores it in the matching nmeaMessage (see nmeaMessageVector.h). The NMEA callbacks are
 * registered with DevIridium9604::setNmeaCallbackPtr() and called by checkCallbacks() - which
 * bufferedPoll() calls automatically.
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUGNMEA: - GNSS NMEA message. See the file description for the callback(s). */
  class urcUUGNMEA : public urcHandler
  {
  public:
    urcUUGNMEA(void) { addURC(IRIDIUM_9604_GNSS_NMEA_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      const char *start = strchr(params, '$'); // Find the start of the NMEA sentence
      if (start == nullptr)
        return false;

      // Find the end of the sentence: the closing quote, or the end of the event
      const char *end = strchr(start, '\"');
      if (end == nullptr)
        end = start + strlen(start);

      device.urcProcessNMEA(start, (size_t)(end - start));
      return true;
    }
  };

  urcRegisterHandler(urcUUGNMEA); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
