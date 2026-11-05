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
 * @file nmeaVTG.h
 *
 * Definitions for the National Marine Electronics Association standard NMEA 0183
 * VTG message: Course over ground and ground speed
 *
 * Based on the NMEA message classes in the SparkFun u-blox GNSS v4 library.
 * The Iridium 9604 delivers NMEA messages from its built-in u-blox M10 GNSS as +UUGNMEA URCs.
 * Enable this message with: setNMEAoutput("VTG", rate, IRIDIUM_9604_NMEA_OUTPUT_URC)
 *
 * The nmeaField.fieldName is taken from the u-blox M10 SPG Interface Description (NMEA 4.11).
 */

#pragma once

#include "../nmeaMessage.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The NMEA VTG message: Course over ground and ground speed. */
  class nmeaVTG : public nmeaMessage
  {
  public:
    const char msgId[4] = "VTG"; ///< The message identifier

    const uint8_t supportedVersions = 1; ///< Reserved for future use

    const uint8_t numCallbackCopies = 1; ///< The number of copies stored for the callback.

    // NMEA defines a maximum length of 82 characters including the $ and CR LF
    const uint8_t messageLength = NMEA_VTG_MAX_LENGTH; ///< The maximum message length (bytes).

    static const uint8_t numFields = 10; ///< The number of fields.

    /** @brief The message fields, by name. */
    const nmeaField nmeaFields[numFields] = {
        {"xxVTG", nmeaDataTypeString, 0},
        {"cogt", nmeaDataTypeNumeric, 1},
        {"cogtUnit", nmeaDataTypeChar, 2},
        {"cogm", nmeaDataTypeNumeric, 3},
        {"cogmUnit", nmeaDataTypeChar, 4},
        {"sogn", nmeaDataTypeNumeric, 5},
        {"sognUnit", nmeaDataTypeChar, 6},
        {"sogk", nmeaDataTypeNumeric, 7},
        {"sogkUnit", nmeaDataTypeChar, 8},
        {"posMode", nmeaDataTypeChar, 9},
    };

    /**
     * @brief Construct a new nmeaVTG object and register it with the NMEA message registry.
     *
     * NMEA VTG: Course over ground and ground speed. Registers this message's identifier, field table and callback-copy
     * count with the base nmeaMessage class via addNMEA(), making it discoverable by the generic
     * NMEA dispatch, field-lookup and callback machinery in DevIridium9604.
     */
    nmeaVTG(void)
    {
      addNMEA(msgId, messageLength, numCallbackCopies, numFields,
              (const void *)&nmeaFields);
    }
  };

  nmeaRegisterMessage(nmeaVTG); ///< Register this message class.

} // namespace SparkFun_Iridium_9604
