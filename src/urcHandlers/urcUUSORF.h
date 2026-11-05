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
 * @file urcUUSORF.h
 *
 * URC handler for +UUSORF: - Receive From command (UDP only) notification
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUSORF (Receive From command (UDP only))".
 * See urcUUSORD.h for where the socket read callbacks are stored.
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUSORF: - Receive From command (UDP only) notification. See the file description for the callback(s). */
  class urcUUSORF : public urcHandler
  {
  public:
    urcUUSORF(void) { addURC(IRIDIUM_9604_READ_UDP_SOCKET_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int socket, length;
      int ret = sscanf(params, "%d,%d", &socket, &length);
      if (ret != 2)
        return false;

      if ((socket < 0) || (socket >= IRIDIUM_9604_NUM_SOCKETS))
        return false;

      device.urcDebug().debugPrintln("processURCEvent: UDP receive");
      device.urcSocketReadIndicationUDP(socket, length);
      return true;
    }
  };

  urcRegisterHandler(urcUUSORF); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
