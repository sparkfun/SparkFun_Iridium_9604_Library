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
 * @file urcUULOC.h
 *
 * URC handler for +UULOC: - Localization information (CellLocate and hybrid positioning)
 *
 * Original: SARA-R5 processURCEvent() "URC: +UULOC (Localization information - CellLocate and hybrid positioning)".
 * Note: +ULOC / +UULOC are not documented in the Iridium 9604 AT commands manual (v1.5 BETA).
 * Callback 0: void (*)(ClockData time, PositionData gps, SpeedData spd, unsigned long uncertainty).
 * Registered with DevIridium9604::setGpsReadCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UULOC: - Localization information (CellLocate and hybrid positioning). See the file description for the callback(s). */
  class urcUULOC : public urcHandler
  {
  public:
    typedef void (*callback_t)(ClockData, PositionData, SpeedData, unsigned long); ///< The callback signature. See the file description.

    urcUULOC(void) { addURC(IRIDIUM_9604_GNSS_REQUEST_LOCATION_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      ClockData clck;
      PositionData gps;
      SpeedData spd;
      unsigned long uncertainty = 0;
      int scanNum;
      int latH = 0, lonH = 0, alt = 0;
      unsigned int speedU = 0, cogU = 0;
      char latL[10], lonL[10];
      int dateStore[5] = {0, 0, 0, 0, 0};
      unsigned int year = 0, ms = 0;

      memset(&clck, 0, sizeof(clck));
      memset(&gps, 0, sizeof(gps));
      memset(&spd, 0, sizeof(spd));

      // This assumes the ULOC response type is "0" or "1" - as selected by gpsRequest detailed
      scanNum = sscanf(params,
                       "%d/%d/%u,%d:%d:%d.%u,%d.%9[^,],%d.%9[^,],%d,%lu,%u,%u,%*s",
                       &dateStore[0], &dateStore[1], &year,
                       &dateStore[2], &dateStore[3], &dateStore[4], &ms,
                       &latH, latL, &lonH, lonL, &alt, &uncertainty,
                       &speedU, &cogU);
      clck.date.day = dateStore[0];
      clck.date.month = dateStore[1];
      clck.date.year = year;
      clck.time.hour = dateStore[2];
      clck.time.minute = dateStore[3];
      clck.time.second = dateStore[4];
      clck.time.ms = ms;

      if (scanNum < 13)
        return false;

      // Found a Location string!
      device.urcDebug().debugPrintln("processURCEvent: location");

      if (latH >= 0)
        gps.lat = (float)latH + ((float)atol(latL) / pow(10, strlen(latL)));
      else
        gps.lat = (float)latH - ((float)atol(latL) / pow(10, strlen(latL)));
      if (lonH >= 0)
        gps.lon = (float)lonH + ((float)atol(lonL) / pow(10, strlen(lonL)));
      else
        gps.lon = (float)lonH - ((float)atol(lonL) / pow(10, strlen(lonL)));
      gps.alt = (float)alt;
      if (scanNum >= 15) // If detailed response, get speed data
      {
        spd.speed = (float)speedU;
        spd.cog = (float)cogU;
      }

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(clck, gps, spd, uncertainty);

      return true;
    }
  };

  urcRegisterHandler(urcUULOC); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
