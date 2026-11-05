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
 * @file nmeaRMC.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * RMC message: Recommended minimum data
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("RMC", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * date (ddmmyy) is kept as nmeaDataTypeString (a raw digit copy) rather than
 * nmeaDataTypeNumeric, so a leading zero in the day or month is not lost.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA RMC message: Recommended minimum data. */
  class nmeaRMC : public nmeaMessage
  {
  public:
    const char msgId[4] = "RMC"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_RMC_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 14; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxRMC", nmeaDataTypeString, 0},
        {"time", nmeaDataTypeTime, 1},
        {"status", nmeaDataTypeChar, 2},
        {"lat", nmeaDataTypeDDMM, 3},
        {"NS", nmeaDataTypeChar, 4},
        {"lon", nmeaDataTypeDDDMM, 5},
        {"EW", nmeaDataTypeChar, 6},
        {"spd", nmeaDataTypeNumeric, 7},
        {"cog", nmeaDataTypeNumeric, 8},
        {"date", nmeaDataTypeString, 9},
        {"mv", nmeaDataTypeNumeric, 10},
        {"mvEW", nmeaDataTypeChar, 11},
        {"posMode", nmeaDataTypeChar, 12},
        {"navStatus", nmeaDataTypeChar, 13},
    };

    /**
     * @brief Construct a new nmeaRMC object and register it with the NMEA message registry.
     *
     * NMEA RMC: Recommended minimum data. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaRMC(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaRMC); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
