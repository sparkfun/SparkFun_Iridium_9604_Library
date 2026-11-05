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
 * @file nmeaGBS.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * GBS message: GNSS satellite fault detection
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("GBS", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * systemId and signalId are hexadecimal - kept as String, not Numeric.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA GBS message: GNSS satellite fault detection. */
  class nmeaGBS : public nmeaMessage
  {
  public:
    const char msgId[4] = "GBS"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_GBS_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 11; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxGBS", nmeaDataTypeString, 0},
        {"time", nmeaDataTypeTime, 1},
        {"errLat", nmeaDataTypeNumeric, 2},
        {"errLon", nmeaDataTypeNumeric, 3},
        {"errAlt", nmeaDataTypeNumeric, 4},
        {"svid", nmeaDataTypeNumeric, 5},
        {"prob", nmeaDataTypeNumeric, 6},
        {"bias", nmeaDataTypeNumeric, 7},
        {"stddev", nmeaDataTypeNumeric, 8},
        {"systemId", nmeaDataTypeString, 9},
        {"signalId", nmeaDataTypeString, 10},
    };

    /**
     * @brief Construct a new nmeaGBS object and register it with the NMEA message registry.
     *
     * NMEA GBS: GNSS satellite fault detection. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaGBS(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaGBS); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
