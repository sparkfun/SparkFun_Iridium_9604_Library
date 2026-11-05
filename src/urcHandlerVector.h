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
 * @file urcHandlerVector.h
 *
 * The collection of registered URC handlers - see urcHandler.h. Replaces the SARA-R5 library's
 * processURCEvent() if-chain and the hard-coded URC list in pruneBacklog().
 */

#pragma once

#include <vector>
#include <string.h>

#include "urcHandler.h"

// ===========================

// Support for individual URCs is contained in these files.
// Individual files can be commented out to save both program memory and RAM. (If a URC is commented
// out, it is no longer kept in the backlog or decoded. Registering a callback for it fails - returns false.)
// The URCs are tried in this order.

// Sockets
#include "urcHandlers/urcUUSORD.h"
#include "urcHandlers/urcUUSORF.h"
#include "urcHandlers/urcUUSOLI.h"
#include "urcHandlers/urcUUSOCL.h"
// Positioning
#include "urcHandlers/urcUULOC.h"
#include "urcHandlers/urcUUGNMEA.h"
// SIM and packet switched data
#include "urcHandlers/urcUUSIMSTAT.h"
#include "urcHandlers/urcUUPSDA.h"
// Internet services
#include "urcHandlers/urcUUHTTPCR.h"
#include "urcHandlers/urcUUMQTTC.h"
#include "urcHandlers/urcUUFTPCR.h"
#include "urcHandlers/urcUUPING.h"
// Network registration
#include "urcHandlers/urcCREG.h"
#include "urcHandlers/urcCEREG.h"
// Satellite
#include "urcHandlers/urcCIEV.h"
#include "urcHandlers/urcAREG.h"

// ===========================

namespace SparkFun_Iridium_9604
{

  /** @brief The collection of registered URC handlers. Replaces the SARA-R5 processURCEvent(). */
  class urcHandlerVector : public SfeDebugPrint
  {
  public:
    std::vector<urcHandler *> urcHandlerVectors; ///< The URC handler objects.

    /** @brief Construct the vector and populate it with one instance of every registered URC handler. */
    urcHandlerVector(void)
    {
      urcHandlerRegistry::get().buildAll(urcHandlerVectors);
    }

    /** @brief Destroy the vector, deleting every handler object it owns. */
    ~urcHandlerVector(void)
    {
      for (auto handler : urcHandlerVectors)
        delete handler;
    }

    /**
     * @brief Find the registered handler for a URC prefix.
     *
     * @param urcPrefix The URC prefix, e.g. "+UUSORD:" (IRIDIUM_9604_READ_SOCKET_URC).
     * @return Pointer to the handler, or nullptr if no handler is registered for that prefix.
     */
    urcHandler *find(const char *urcPrefix)
    {
      for (auto handler : urcHandlerVectors)
      {
        if (handler->amI(urcPrefix))
          return handler;
      }
      return nullptr;
    }

    /**
     * @brief Register (or clear) a user callback for a URC.
     *
     * @param urcPrefix The URC prefix, e.g. "+UUSORD:".
     * @param callback The callback, cast to urcCallback_t. nullptr clears the callback.
     * @param index Which of the URC's callbacks to set. Usually 0.
     * @return true on success; false if no handler is registered for that prefix or index is out of range.
     */
    bool setCallback(const char *urcPrefix, urcCallback_t callback, uint8_t index = 0)
    {
      urcHandler *handler = find(urcPrefix);
      if (handler == nullptr)
        return false;
      return handler->setCallback(callback, index);
    }

    /**
     * @brief Does this event contain a URC we want to keep in the backlog? Used by pruneBacklog().
     */
    bool isURC(const char *event)
    {
      for (auto handler : urcHandlerVectors)
      {
        if (handler->_keepInBacklog && (handler->match(event) != nullptr))
          return true;
      }
      return false;
    }

    /**
     * @brief Pass an event to the handlers. The first handler which matches and decodes it, wins.
     *
     * @param device The DevIridium9604 services available to the handlers.
     * @param event One event (one line, with the CR LF removed).
     * @return true if a handler decoded the event.
     */
    bool processEvent(urcHandlerInterface &device, const char *event)
    {
      for (auto handler : urcHandlerVectors)
      {
        const char *params = handler->match(event);
        if (params != nullptr)
        {
          if (handler->process(device, params))
            return true;
        }
      }
      return false;
    }
  };

} // namespace SparkFun_Iridium_9604
