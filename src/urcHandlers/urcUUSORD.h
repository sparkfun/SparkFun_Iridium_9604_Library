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
 * @file urcUUSORD.h
 *
 * URC handler for +UUSORD: - Read Socket Data notification
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUSORD (Read Socket Data)".
 * The data is read by DevIridium9604 (urcSocketReadIndication / urcSocketReadIndicationUDP) and passed to the
 * socket read callbacks: setSocketReadCallback() and setSocketReadCallbackPlus(). Those callbacks are shared
 * with +UUSORF and so are stored in DevIridium9604, not here.
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUSORD: - Read Socket Data notification. See the file description for the callback(s). */
  class urcUUSORD : public urcHandler
  {
  public:
    urcUUSORD(void) { addURC(IRIDIUM_9604_READ_SOCKET_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int socket, length;
      int ret = sscanf(params, "%d,%d", &socket, &length);
      if (ret != 2)
        return false;

      if ((socket < 0) || (socket >= IRIDIUM_9604_NUM_SOCKETS))
        return false;

      device.urcDebug().debugPrintln("processURCEvent: read socket data");
      // From the AT Commands Manual:
      // "For the UDP socket type the URC +UUSORD: <socket>,<length> notifies that a UDP packet has been received,
      //  either when buffer is empty or after a UDP packet has been read and one or more packets are stored in the
      //  buffer."
      // So we need to check if this is a TCP socket or a UDP socket:
      //  If UDP, we call urcSocketReadIndicationUDP.
      //  Otherwise, we call urcSocketReadIndication.
      if (device.urcGetLastSocketProtocol(socket) == IRIDIUM_9604_UDP)
      {
        device.urcDebug().debugPrintln("processURCEvent: received +UUSORD but socket is UDP. Calling parseSocketReadIndicationUDP");
        device.urcSocketReadIndicationUDP(socket, length);
      }
      else
        device.urcSocketReadIndication(socket, length);
      return true;
    }
  };

  urcRegisterHandler(urcUUSORD); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
