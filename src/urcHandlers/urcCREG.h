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
 * @file urcCREG.h
 *
 * URC handler for +CREG: - Network registration status
 *
 * Original: SARA-R5 processURCEvent() "URC: +CREG".
 * Callback 0: void (*)(IRIDIUM_9604_registration_status_t status, unsigned int lac, unsigned int ci, int Act).
 * Registered with DevIridium9604::setRegistrationCallback() - which also enables the URC with location information (=2).
 * Note: the response to AT+CREG? is not decoded here - it has fewer parameters - and so is ignored.
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +CREG: - Network registration status. See the file description for the callback(s). */
  class urcCREG : public urcHandler
  {
  public:
    typedef void (*callback_t)(IRIDIUM_9604_registration_status_t, unsigned int, unsigned int, int); ///< The callback signature. See the file description.

    urcCREG(void) { addURC(IRIDIUM_9604_REGISTRATION_STATUS_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int status = 0;
      unsigned int area = 0, ci = 0;
      int Act = 0;
      int scanNum = sscanf(params, "%d,\"%4x\",\"%x\",%d", &status, &area, &ci, &Act);
      if (scanNum != 4)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: CREG");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])((IRIDIUM_9604_registration_status_t)status, area, ci, Act);

      return true;
    }
  };

  urcRegisterHandler(urcCREG); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
