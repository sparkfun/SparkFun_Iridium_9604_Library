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
 * @file urcUUSOLI.h
 *
 * URC handler for +UUSOLI: - Set Listening Socket: incoming connection
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUSOLI (Set Listening Socket)" and parseSocketListenIndication().
 * Callback 0: void (*)(int listeningSocket, sfe_ip_address_t localIP, unsigned int listeningPort,
 *                      int socket, sfe_ip_address_t remoteIP, unsigned int port)
 * Registered with DevIridium9604::setSocketListenCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUSOLI: - Set Listening Socket: incoming connection. See the file description for the callback(s). */
  class urcUUSOLI : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, sfe_ip_address_t, unsigned int, int, sfe_ip_address_t, unsigned int); ///< The callback signature. See the file description.

    urcUUSOLI(void) { addURC(IRIDIUM_9604_LISTEN_SOCKET_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int socket = 0;
      int listenSocket = 0;
      unsigned int port = 0;
      unsigned int listenPort = 0;
      sfe_ip_address_t remoteIP = {0, 0, 0, 0};
      sfe_ip_address_t localIP = {0, 0, 0, 0};
      int remoteIPstore[4] = {0, 0, 0, 0};
      int localIPstore[4] = {0, 0, 0, 0};

      int ret = sscanf(params,
                       "%d,\"%d.%d.%d.%d\",%u,%d,\"%d.%d.%d.%d\",%u",
                       &socket,
                       &remoteIPstore[0], &remoteIPstore[1], &remoteIPstore[2], &remoteIPstore[3],
                       &port, &listenSocket,
                       &localIPstore[0], &localIPstore[1], &localIPstore[2], &localIPstore[3],
                       &listenPort);
      for (int i = 0; i <= 3; i++)
      {
        if (ret >= 5)
          remoteIP[i] = (uint8_t)remoteIPstore[i];
        if (ret >= 11)
          localIP[i] = (uint8_t)localIPstore[i];
      }
      if (ret < 5)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: socket listen");
      device.urcSocketListenIndication(localIP, remoteIP); // Record the addresses for lastRemoteIP()

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(listenSocket, localIP, listenPort, socket, remoteIP, port);

      return true;
    }
  };

  urcRegisterHandler(urcUUSOLI); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
