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
 * @file urcAREG.h
 *
 * URC handler for +AREG: - SBD Automatic Registration event
 *
 * New for the Iridium 9604. Enabled with AT+SBDAREG (DevIridium9604::setSBDAutoRegistration()).
 *   +AREG:\<event\>,\<reg error\>
 * Callback 0: void (*)(IRIDIUM_9604_areg_event_t event, int regError). Registered with setSBDAutoRegistrationCallback().
 * \<reg error\> is positive: 0 = no error; see getSBDErrorString().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +AREG: - SBD Automatic Registration event. See the file description for the callback(s). */
  class urcAREG : public urcHandler
  {
  public:
    typedef void (*callback_t)(IRIDIUM_9604_areg_event_t, int); ///< The callback signature. See the file description.

    urcAREG(void) { addURC(IRIDIUM_9604_SBD_AUTO_REGISTRATION_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int event, regError;
      int scanNum = sscanf(params, "%d,%d", &event, &regError);
      if (scanNum == 1) // Be tolerant of a missing <reg error>
        regError = 0;
      else if (scanNum != 2)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: SBD automatic registration");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])((IRIDIUM_9604_areg_event_t)event, regError);

      return true;
    }
  };

  urcRegisterHandler(urcAREG); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
