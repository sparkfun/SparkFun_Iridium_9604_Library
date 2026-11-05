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
 * @file urcUUMQTTC.h
 *
 * URC handler for +UUMQTTC: - MQTT Command Result
 *
 * Original: SARA-R5 processURCEvent() "URC: +UUMQTTC (MQTT Command Result)".
 * Callback 0: void (*)(int command, int result). Registered with DevIridium9604::setMQTTCommandCallback().
 */

#pragma once

#include "../urcHandler.h"

namespace SparkFun_Iridium_9604
{

  /** @brief The URC handler for +UUMQTTC: - MQTT Command Result. See the file description for the callback(s). */
  class urcUUMQTTC : public urcHandler
  {
  public:
    typedef void (*callback_t)(int, int); ///< The callback signature. See the file description.

    urcUUMQTTC(void) { addURC(IRIDIUM_9604_MQTT_COMMAND_URC); }

    bool process(urcHandlerInterface &device, const char *params)
    {
      int command, result;
      int qos = -1;
      int scanNum = sscanf(params, "%d,%d", &command, &result);
      if ((scanNum == 2) && (command == IRIDIUM_9604_MQTT_COMMAND_SUBSCRIBE))
      {
        char topicC[100] = "";
        scanNum = sscanf(params, "%*d,%*d,%d,\"%99[^\"]\"", &qos, topicC);
        if (scanNum < 2) // Subscribe URC without QoS and topic? Still report the command and result
          scanNum = 2;
      }
      if (scanNum != 2)
        return false;

      device.urcDebug().debugPrintln("processURCEvent: MQTT command result");

      if (_callbackPtr[0] != nullptr)
        ((callback_t)_callbackPtr[0])(command, result);

      return true;
    }
  };

  urcRegisterHandler(urcUUMQTTC); ///< Register this URC handler class.

} // namespace SparkFun_Iridium_9604
