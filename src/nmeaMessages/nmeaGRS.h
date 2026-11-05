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
 * @file nmeaGRS.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * GRS message: GNSS range residuals
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("GRS", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * GRS always contains 12 residual fields (unused fields are empty). They are named residual1 to
 * residual12 - the u-blox Interface Description calls them {residual}. The order of the residuals
 * matches the order of the satellites in the GSA message. systemId and signalId are hexadecimal -
 * kept as String, not Numeric.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA GRS message: GNSS range residuals. */
  class nmeaGRS : public nmeaMessage
  {
  public:
    const char msgId[4] = "GRS"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 6; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_GRS_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 17; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxGRS", nmeaDataTypeString, 0},
        {"time", nmeaDataTypeTime, 1},
        {"mode", nmeaDataTypeDigit, 2},
        {"residual1", nmeaDataTypeNumeric, 3},
        {"residual2", nmeaDataTypeNumeric, 4},
        {"residual3", nmeaDataTypeNumeric, 5},
        {"residual4", nmeaDataTypeNumeric, 6},
        {"residual5", nmeaDataTypeNumeric, 7},
        {"residual6", nmeaDataTypeNumeric, 8},
        {"residual7", nmeaDataTypeNumeric, 9},
        {"residual8", nmeaDataTypeNumeric, 10},
        {"residual9", nmeaDataTypeNumeric, 11},
        {"residual10", nmeaDataTypeNumeric, 12},
        {"residual11", nmeaDataTypeNumeric, 13},
        {"residual12", nmeaDataTypeNumeric, 14},
        {"systemId", nmeaDataTypeString, 15},
        {"signalId", nmeaDataTypeString, 16},
    };

    /**
     * @brief Construct a new nmeaGRS object and register it with the NMEA message registry.
     *
     * NMEA GRS: GNSS range residuals. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaGRS(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaGRS); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
