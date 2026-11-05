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
 * @file nmeaGST.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * GST message: GNSS pseudorange error statistics
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("GST", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA GST message: GNSS pseudorange error statistics. */
  class nmeaGST : public nmeaMessage
  {
  public:
    const char msgId[4] = "GST"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_GST_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 9; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxGST", nmeaDataTypeString, 0},
        {"time", nmeaDataTypeTime, 1},
        {"rangeRms", nmeaDataTypeNumeric, 2},
        {"stdMajor", nmeaDataTypeNumeric, 3},
        {"stdMinor", nmeaDataTypeNumeric, 4},
        {"orient", nmeaDataTypeNumeric, 5},
        {"stdLat", nmeaDataTypeNumeric, 6},
        {"stdLon", nmeaDataTypeNumeric, 7},
        {"stdAlt", nmeaDataTypeNumeric, 8},
    };

    /**
     * @brief Construct a new nmeaGST object and register it with the NMEA message registry.
     *
     * NMEA GST: GNSS pseudorange error statistics. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaGST(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaGST); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
