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
 * @file urcCEREG.h
 *
 * URC handler for +CEREG: - EPS network registration status
 *
 * Original: SARA-R5 processURCEvent() "URC: +CEREG".
 * Callback 0: void (*)(IRIDIUM_9604_registration_status_t status, unsigned int tac, unsigned int ci, int Act).
 * Registered with DevIridium9604::setEpsRegistrationCallback() - which also enables the URC with location information (=2).
 * Note: the response to AT+CEREG? is not decoded here - it has fewer parameters - and so is ignored.
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +CEREG: - EPS network registration status. See the file description for the callback(s). */
  class urcCEREG : public urcHandler
  {
  public:
    typedef void (*callback_t)(IRIDIUM_9604_registration_status_t, unsigned int, unsigned int, int); ///< The callback signature. See the file description.

    urcCEREG(void) { addURC(IRIDIUM_9604_EPSREGISTRATION_STATUS_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int status = 0;
      unsigned int area = 0, ci = 0;
      int Act = 0;
      int scanNum = sscanf(params, "%d,\"%4x\",\"%x\",%d", &status, &area, &ci, &Act);
      if (scanNum != 4)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: CEREG");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])((IRIDIUM_9604_registration_status_t)status, area, ci, Act);

      return true;
    }
  };

  urcRegisterHandler(urcCEREG); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
