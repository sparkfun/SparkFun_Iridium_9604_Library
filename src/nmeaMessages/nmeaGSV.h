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
 * @file nmeaGSV.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * GSV message: GNSS satellites in view
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("GSV", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 *
 * Unlike most NMEA messages, GSV is variable length: a header (xxGSV, numMsg, msgNum, numSV) is
 * followed by 1 to 4 repeated blocks (svid, elv, az, cno - one per satellite), followed by a footer
 * (signalId). Several GSV sentences are sent per constellation per navigation cycle. The callback
 * storage is a ring buffer, so a burst of GSV URCs is not lost before checkCallbacks() drains it.
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA GSV message: GNSS satellites in view. */
  class nmeaGSV : public nmeaMessage
  {
  public:
    const char msgId[4] = "GSV"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 54; ///< Up to 9 GSV messages per constellation, 6 constellations;

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_GSV_MAX_LENGTH; ///< The maximum message length (bytes).

    // Header: xxGSV, numMsg, msgNum, numSV. Footer: signalId. numFields is interpreted as
    // excluding the repeated blocks - see nmeaMessage::extractFieldFrom().
    static const uint8_t numHeaderFields = 4; ///< The number of header fields.
    static const uint8_t numFields = 5; ///< numHeaderFields (4) + footer (1)

    // One block per satellite: svid, elv, az, cno.
    static const uint8_t numBlockFields = 4; ///< The number of fields in each repeated block.
    static const uint8_t maxNumBlocks = 4; ///< Up to 4 satellites per GSV sentence

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxGSV", nmeaDataTypeString, 0},    // Header (implied by fieldNumber < numHeaderFields)
        {"numMsg", nmeaDataTypeDigit, 1},    // Header (implied by fieldNumber < numHeaderFields)
        {"msgNum", nmeaDataTypeDigit, 2},    // Header (implied by fieldNumber < numHeaderFields)
        {"numSV", nmeaDataTypeNumeric, 3},   // Header (implied by fieldNumber < numHeaderFields)
        {"signalId", nmeaDataTypeString, 4}, // Footer (implied by fieldNumber >= numHeaderFields). Hexadecimal - kept as String, not Numeric
    };

    /** @brief The repeated block fields, by name. */
    const nmeaField nmeaBlockFields[numBlockFields] = {
        {"svid", nmeaDataTypeNumeric, 0},
        {"elv", nmeaDataTypeNumeric, 1},
        {"az", nmeaDataTypeNumeric, 2},
        {"cno", nmeaDataTypeNumeric, 3},
    };

    /**
     * @brief Construct a new nmeaGSV object and register it with the NMEA message registry.
     *
     * NMEA GSV: GNSS satellites in view. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaGSV(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields,
              (const void *)&nmeaBlockFields, numBlockFields, numHeaderFields, maxNumBlocks);
    }
  };

  nmeaRegisterMessage(nmeaGSV); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
