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
 * @file nmeaGSA.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * GSA message: GNSS DOP and active satellites
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("GSA", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * GSA always contains 12 satellite ID fields (unused fields are empty). They are named svid1 to
 * svid12 - the u-blox Interface Description calls them {svid}. One GSA message is output per GNSS
 * system - so up to six GSA messages can arrive per navigation solution. systemId is hexadecimal -
 * kept as String, not Numeric.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA GSA message: GNSS DOP and active satellites. */
  class nmeaGSA : public nmeaMessage
  {
  public:
    const char msgId[4] = "GSA"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 6; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_GSA_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 19; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxGSA", nmeaDataTypeString, 0},
        {"opMode", nmeaDataTypeChar, 1},
        {"navMode", nmeaDataTypeDigit, 2},
        {"svid1", nmeaDataTypeNumeric, 3},
        {"svid2", nmeaDataTypeNumeric, 4},
        {"svid3", nmeaDataTypeNumeric, 5},
        {"svid4", nmeaDataTypeNumeric, 6},
        {"svid5", nmeaDataTypeNumeric, 7},
        {"svid6", nmeaDataTypeNumeric, 8},
        {"svid7", nmeaDataTypeNumeric, 9},
        {"svid8", nmeaDataTypeNumeric, 10},
        {"svid9", nmeaDataTypeNumeric, 11},
        {"svid10", nmeaDataTypeNumeric, 12},
        {"svid11", nmeaDataTypeNumeric, 13},
        {"svid12", nmeaDataTypeNumeric, 14},
        {"PDOP", nmeaDataTypeNumeric, 15},
        {"HDOP", nmeaDataTypeNumeric, 16},
        {"VDOP", nmeaDataTypeNumeric, 17},
        {"systemId", nmeaDataTypeString, 18},
    };

    /**
     * @brief Construct a new nmeaGSA object and register it with the NMEA message registry.
     *
     * NMEA GSA: GNSS DOP and active satellites. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaGSA(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaGSA); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
