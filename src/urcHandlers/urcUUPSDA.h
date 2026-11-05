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
 * @file urcUUPSDA.h
 *
 * URC handler for +UUPSDA: - Packet Switched Data Action result
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUPSDA (Packet Switched Data Action)".
 * Note: +UPSDA / +UUPSDA are not documented in the Iridium 9604 AT commands manual (v1.5 BETA).
 * Callback 0: void (*)(int result, sfe_ip_address_t ip). Registered with DevIridium9604::setPSDActionCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUPSDA: - Packet Switched Data Action result. See the file description for the callback(s). */
  class urcUUPSDA : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, sfe_ip_address_t); ///< The callback signature. See the file description.

    urcUUPSDA(void) { addURC(IRIDIUM_9604_MESSAGE_PDP_ACTION_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int result;
      sfe_ip_address_t remoteIP = {0, 0, 0, 0};
      int remoteIPstore[4];

      int scanNum = sscanf(params, "%d,\"%d.%d.%d.%d\"",
                           &result, &remoteIPstore[0], &remoteIPstore[1], &remoteIPstore[2], &remoteIPstore[3]);
      if (scanNum != 5)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: packet switched data action");

      for (int i = 0; i <= 3; i++)
        remoteIP[i] = (uint8_t)remoteIPstore[i];

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(result, remoteIP);

      return true;
    }
  };

  urcRegisterHandler(urcUUPSDA); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
