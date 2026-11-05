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
 * @file nmeaZDA.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * ZDA message: Time and date
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("ZDA", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * day and month use the String type so we record the leading zero correctly.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA ZDA message: Time and date. */
  class nmeaZDA : public nmeaMessage
  {
  public:
    const char msgId[4] = "ZDA"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_ZDA_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 7; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxZDA", nmeaDataTypeString, 0},
        {"time", nmeaDataTypeTime, 1},
        {"day", nmeaDataTypeString, 2},
        {"month", nmeaDataTypeString, 3},
        {"year", nmeaDataTypeNumeric, 4},
        {"ltzh", nmeaDataTypeNumeric, 5},
        {"ltzn", nmeaDataTypeNumeric, 6},
    };

    /**
     * @brief Construct a new nmeaZDA object and register it with the NMEA message registry.
     *
     * NMEA ZDA: Time and date. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaZDA(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaZDA); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
