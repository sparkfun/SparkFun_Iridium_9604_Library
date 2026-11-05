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
 * @file nmeaDTM.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * DTM message: Datum reference
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("DTM", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA DTM message: Datum reference. */
  class nmeaDTM : public nmeaMessage
  {
  public:
    const char msgId[4] = "DTM"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_DTM_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 9; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxDTM", nmeaDataTypeString, 0},
        {"datum", nmeaDataTypeString, 1},
        {"subDatum", nmeaDataTypeString, 2},
        {"lat", nmeaDataTypeNumeric, 3},
        {"NS", nmeaDataTypeChar, 4},
        {"lon", nmeaDataTypeNumeric, 5},
        {"EW", nmeaDataTypeChar, 6},
        {"alt", nmeaDataTypeNumeric, 7},
        {"refDatum", nmeaDataTypeString, 8},
    };

    /**
     * @brief Construct a new nmeaDTM object and register it with the NMEA message registry.
     *
     * NMEA DTM: Datum reference. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaDTM(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaDTM); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
