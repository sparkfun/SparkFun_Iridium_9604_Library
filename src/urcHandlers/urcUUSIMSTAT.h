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
 * @file urcUUSIMSTAT.h
 *
 * URC handler for +UUSIMSTAT: - SIM state
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUSIMSTAT (SIM Status)".
 * Callback 0: void (*)(IRIDIUM_9604_sim_states_t state). Registered with DevIridium9604::setSIMstateReportCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUSIMSTAT: - SIM state. See the file description for the callback(s). */
  class urcUUSIMSTAT : public urcHandler
  {
  public:
    typedef void (*callback_t)(IRIDIUM_9604_sim_states_t); ///< The callback signature. See the file description.

    urcUUSIMSTAT(void) { addURC(IRIDIUM_9604_SIM_STATE_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int stateStore;
      int scanNum = sscanf(params, "%d", &stateStore);
      if (scanNum != 1)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: SIM status");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])((IRIDIUM_9604_sim_states_t)stateStore);

      return true;
    }
  };

  urcRegisterHandler(urcUUSIMSTAT); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
