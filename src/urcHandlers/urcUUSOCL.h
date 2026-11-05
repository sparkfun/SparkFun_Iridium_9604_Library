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
 * @file urcUUSOCL.h
 *
 * URC handler for +UUSOCL: - Close Socket notification
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUSOCL (Close Socket)".
 * Callback 0: void (*)(int socket). Registered with DevIridium9604::setSocketCloseCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUSOCL: - Close Socket notification. See the file description for the callback(s). */
  class urcUUSOCL : public urcHandler
  {
  public:
    typedef void (*callback_t)(int); ///< The callback signature. See the file description.

    urcUUSOCL(void) { addURC(IRIDIUM_9604_CLOSE_SOCKET_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int socket;
      int ret = sscanf(params, "%d", &socket);
      if (ret != 1)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: socket close");
      if ((socket >= 0) && (socket <= 6))
      {
        if (_callbackPtr[0] != nullptr)
          ((callback_t)_callbackPtr[0])(socket);
      }
      return true;
    }
  };

  urcRegisterHandler(urcUUSOCL); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
