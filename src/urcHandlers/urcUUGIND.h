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
 * @file urcUUGIND.h
 *
 * URC handler for +UUGIND: - Assisted GNSS indication. New for the Iridium 9604.
 *
 * Enabled with AT+UGIND=1 (setGNSSAidingIndication(true)).
 * +UUGIND: 0,<GNSS_systems> - the currently activated GNSS systems
 * +UUGIND: <aid_mode>,<result> - the result of an aiding operation (aid_mode 1, 2, 4 or 8; result 0 = no error)
 * Callback 0: void (*)(int aidMode, int result). Registered with DevIridium9604::setGNSSAidingCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUGIND: - Assisted GNSS indication. See the file description for the callback(s). */
  class urcUUGIND : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, int); ///< The callback signature. See the file description.

    urcUUGIND(void) { addURC(IRIDIUM_9604_GNSS_ASSISTED_IND_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int aidMode, result;
      if (sscanf(params, "%d,%d", &aidMode, &result) != 2)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: GNSS aiding indication");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(aidMode, result);

      return true;
    }
  };

  urcRegisterHandler(urcUUGIND); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
