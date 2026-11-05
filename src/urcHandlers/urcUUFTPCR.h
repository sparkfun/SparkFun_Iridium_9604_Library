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
 * @file urcUUFTPCR.h
 *
 * URC handler for +UUFTPCR: - FTP Command Result
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUFTPCR (FTP Command Result)".
 * Callback 0: void (*)(int command, int result). Registered with DevIridium9604::setFTPCommandCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUFTPCR: - FTP Command Result. See the file description for the callback(s). */
  class urcUUFTPCR : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, int); ///< The callback signature. See the file description.

    urcUUFTPCR(void) { addURC(IRIDIUM_9604_FTP_COMMAND_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int ftpCmd;
      int ftpResult;
      int scanNum = sscanf(params, "%d,%d", &ftpCmd, &ftpResult);
      if (scanNum != 2)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: FTP command result");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(ftpCmd, ftpResult);

      return true;
    }
  };

  urcRegisterHandler(urcUUFTPCR); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
