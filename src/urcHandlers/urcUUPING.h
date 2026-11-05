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
 * @file urcUUPING.h
 *
 * URC handler for +UUPING: - Ping Result
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUPING (Ping Result)".
 * Callback 0: void (*)(int retry, int p_size, sfe_string_t remote_hostname, sfe_ip_address_t ip, int ttl, long rtt).
 * Registered with DevIridium9604::setPingCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUPING: - Ping Result. See the file description for the callback(s). */
  class urcUUPING : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, int, sfe_string_t, sfe_ip_address_t, int, long); ///< The callback signature. See the file description.

    urcUUPING(void) { addURC(IRIDIUM_9604_PING_COMMAND_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int retry = 0;
      int p_size = 0;
      int ttl = 0;
      sfe_string_t remote_host = "";
      sfe_ip_address_t remoteIP = {0, 0, 0, 0};
      long rtt = 0;

      // Try to extract the UUPING retries and payload size
      int scanNum = sscanf(params, "%d,%d,", &retry, &p_size);
      if (scanNum != 2)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: ping");

      const char *searchPtr = strchr(params, '\"'); // Search to the first quote
      if (searchPtr != nullptr)
      {
        // Extract the remote host name, stop at the next quote
        while ((*(++searchPtr) != '\"') && (*searchPtr != '\0'))
        {
          remote_host += *(searchPtr);
        }

        if (*searchPtr != '\0') // Make sure we found a quote
        {
          int remoteIPstore[4];
          scanNum = sscanf(searchPtr, "\",\"%d.%d.%d.%d\",%d,%ld",
                           &remoteIPstore[0], &remoteIPstore[1], &remoteIPstore[2], &remoteIPstore[3], &ttl, &rtt);
          if (scanNum == 6) // Make sure we extracted enough data
          {
            for (int i = 0; i <= 3; i++)
              remoteIP[i] = (uint8_t)remoteIPstore[i];

            if (_callbackPtr[0] != nullptr)
              ((callback_t)_callbackPtr[0])(retry, p_size, remote_host, remoteIP, ttl, rtt);
          }
        }
      }
      return true;
    }
  };

  urcRegisterHandler(urcUUPING); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
