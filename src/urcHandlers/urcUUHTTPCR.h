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
 * @file urcUUHTTPCR.h
 *
 * URC handler for +UUHTTPCR: - HTTP Command Result
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUHTTPCR (HTTP Command Result)".
 * Callback 0: void (*)(int profile, int command, int result). Registered with DevIridium9604::setHTTPCommandCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUHTTPCR: - HTTP Command Result. See the file description for the callback(s). */
  class urcUUHTTPCR : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, int, int); ///< The callback signature. See the file description.

    urcUUHTTPCR(void) { addURC(IRIDIUM_9604_HTTP_COMMAND_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int profile, command, result;
      int scanNum = sscanf(params, "%d,%d,%d", &profile, &command, &result);
      if (scanNum != 3)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: HTTP command result");

      if ((profile >= 0) && (profile < IRIDIUM_9604_NUM_HTTP_PROFILES))
      {
        if (_callbackPtr[0] != nullptr)
          ((callback_t)_callbackPtr[0])(profile, command, result);
      }

      return true;
    }
  };

  urcRegisterHandler(urcUUHTTPCR); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
