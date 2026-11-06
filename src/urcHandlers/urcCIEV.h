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
 * @file urcCIEV.h
 *
 * URC handler for +CIEV: - Satellite Indicator Event
 *
 * New for the Iridium 9604. Enabled with AT+CIER (DevIridium9604::setIndicatorEventReporting()).
 *   +CIEV:0,\<rssi\>                                    signal quality: 0-5 bars
 *   +CIEV:1,\<value\>                                   service availability: 0 unavailable, 1 available
 *   +CIEV:3,\<sv_id\>,\<beam_id\>,\<sv_bm\>,\<x\>,\<y\>,\<z\>     SV and beam coordinates
 * The latest signal quality and service availability are also recorded by DevIridium9604 - see
 * getSatelliteSignalQuality() and isSatelliteServiceAvailable().
 * Callback 0: void (*)(int signalQuality)                       setSatelliteSignalQualityCallback()
 * Callback 1: void (*)(bool serviceAvailable)                   setSatelliteServiceAvailabilityCallback()
 * Callback 2: void (*)(IRIDIUM_9604_sv_beam_coords_t coords)    setSatelliteSVBeamCallback()
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +CIEV: - Satellite Indicator Event. See the file description for the callback(s). */
  class urcCIEV : public urcHandler
  {
  public:
    typedef void (*signalCallback_t)(int); ///< Callback 0: signal quality.
    typedef void (*serviceCallback_t)(bool); ///< Callback 1: service availability.
    typedef void (*svBeamCallback_t)(IRIDIUM_9604_sv_beam_coords_t); ///< Callback 2: SV and beam coordinates.

    static const int ciev9604Offset = 50; ///< The 9604 reports indicator 0 as 50, 1 as 51 etc.

    urcCIEV(void) { addURC(IRIDIUM_9604_SAT_INDICATOR_EVENT_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int indicator, value;
      int scanNum = sscanf(params, "%d,%d", &indicator, &value);
      if (scanNum != 2)
        return false;

      // The manual documents indicators 0, 1, 2 and 3. But the 9604 (network stack version 03.00.10) reports
      // +CIEV:50,<rssi> and +CIEV:51,<value>. Accept both: 5x is treated as x
      if ((indicator >= ciev9604Offset) && (indicator <= (ciev9604Offset + IRIDIUM_9604_CIEV_SV_BEAM_COORDINATES)))
        indicator -= ciev9604Offset;

      if (indicator == IRIDIUM_9604_CIEV_SIGNAL_QUALITY)
      {
        device.urcDebug().debugPrintln("processURCEvent: satellite signal quality");
        device.urcIndicatorEvent(indicator, value);
        if (_callbackPtr[0] != nullptr)
          ((signalCallback_t)_callbackPtr[0])(value);
        return true;
      }
      else if (indicator == IRIDIUM_9604_CIEV_SERVICE_AVAILABILITY)
      {
        device.urcDebug().debugPrintln("processURCEvent: satellite service availability");
        device.urcIndicatorEvent(indicator, value);
        if (_callbackPtr[1] != nullptr)
          ((serviceCallback_t)_callbackPtr[1])(value != 0);
        return true;
      }
      else if (indicator == IRIDIUM_9604_CIEV_SV_BEAM_COORDINATES)
      {
        IRIDIUM_9604_sv_beam_coords_t coords;
        scanNum = sscanf(params, "%*d,%d,%d,%d,%d,%d,%d", &coords.svId, &coords.beamId, &coords.svBm, &coords.x, &coords.y, &coords.z);
        if (scanNum != 6)
          return false;
        device.urcDebug().debugPrintln("processURCEvent: satellite SV and beam coordinates");
        if (_callbackPtr[2] != nullptr)
          ((svBeamCallback_t)_callbackPtr[2])(coords);
        return true;
      }

      // Deprecated (antenna) or unknown indicator
      device.urcIndicatorEvent(indicator, value);
      return true;
    }
  };

  urcRegisterHandler(urcCIEV); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
