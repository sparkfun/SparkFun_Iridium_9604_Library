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
 * @file nmeaMessageVector.h
 *
 * The collection of registered NMEA messages, and the generic by-name operations on them.
 *
 * Based on nmeaMessageVector.h from the SparkFun u-blox GNSS v4 library. Changes for the Iridium 9604:
 *  - everything is inside namespace SparkFun_Iridium_9604
 *  - the u-blox automatic / implicit-update / file-buffer / CFG-MSGOUT key methods are replaced by
 *    the AT+UGNMEA URC / memory destination flags (isURCEnabled() etc.)
 *  - storePayload() is the live NMEA dispatch path: DevIridium9604::processNMEA() calls it for every
 *    valid NMEA sentence received in a +UUGNMEA URC or in the AT+UGNMEA? (memory buffer) response
 */

#pragma once

#include <vector>
#include <string.h>

#include "nmeaMessage.h"

// ===========================

// Support for individual NMEA messages is contained in these files.
// Individual files can be commented out to save both program memory and RAM.
// All thirteen messages supported by AT+UGNMEA are included by default.

#include "nmeaMessages/nmeaDTM.h"
#include "nmeaMessages/nmeaGBS.h"
#include "nmeaMessages/nmeaGGA.h"
#include "nmeaMessages/nmeaGLL.h"
#include "nmeaMessages/nmeaGNS.h"
#include "nmeaMessages/nmeaGRS.h"
#include "nmeaMessages/nmeaGSA.h"
#include "nmeaMessages/nmeaGST.h"
#include "nmeaMessages/nmeaGSV.h"
#include "nmeaMessages/nmeaRMC.h"
#include "nmeaMessages/nmeaVLW.h"
#include "nmeaMessages/nmeaVTG.h"
#include "nmeaMessages/nmeaZDA.h"

// ===========================

#include "sfe_debug.h" // Shared base for debugPrint()/debugPrintln()

namespace SparkFun_Iridium_9604
{

  /** @brief The collection of NMEA message objects. */
  class nmeaMessageVector : public SfeDebugPrint
  {
  public:
    std::vector<nmeaMessage *> nmeaMessageVectors; ///< The NMEA message objects.

    /**
     * @brief Construct the vector and populate it with one instance of every registered NMEA message.
     *
     * Asks nmeaMessageRegistry to build one instance of every message class that self-registered
     * via nmeaRegisterMessage() in its own header.
     */
    nmeaMessageVector(void)
    {
      nmeaMessageRegistry::get().buildAll(nmeaMessageVectors);
    }

    /**
     * @brief Destroy the vector, deleting every message object it owns.
     */
    ~nmeaMessageVector(void)
    {
      for (auto msg : nmeaMessageVectors)
        delete msg;
    }

    /**
     * @brief Find the registered message object for a given NMEA message identifier.
     *
     * @param msgId The 3-character NMEA message identifier to look up (e.g. "GGA").
     * @return Pointer to the matching nmeaMessage, or nullptr if no message is registered under that id.
     */
    nmeaMessage *find(const char *msgId)
    {
      if (msgId == nullptr)
        return nullptr;
      for (auto msg : nmeaMessageVectors)
      {
        if (msg->amI(msgId))
          return msg;
      }
      return nullptr;
    }

    /** @brief Find the registered message object by its name. Equivalent to find(). */
    nmeaMessage *findByName(const char *msgId)
    {
      return find(msgId);
    }

    /**
     * @brief Lazily allocate a registered message's raw payload storage.
     *
     * @param msgId The NMEA message identifier to look up.
     * @return NMEA_STATUS_SUCCESS on success, NMEA_STATUS_INVALID_ARG if no message is registered
     * under msgId, or NMEA_STATUS_MEM_ERR if the allocation failed.
     */
    nmea_status_e initStorage(const char *msgId)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      return (msg->initStorage() ? NMEA_STATUS_SUCCESS : NMEA_STATUS_MEM_ERR);
    }

    /** @brief Get whether the module has been told to output this message as a +UUGNMEA URC. */
    nmea_status_e isURCEnabled(const char *msgId, bool *enabled)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      *enabled = msg->_urcEnabled;
      return NMEA_STATUS_SUCCESS;
    }
    /** @brief Record whether the module has been told to output this message as a +UUGNMEA URC. */
    nmea_status_e setURCEnabled(const char *msgId, bool enabled)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      msg->_urcEnabled = enabled;
      return NMEA_STATUS_SUCCESS;
    }

    /** @brief Get whether the module has been told to store this message in its internal (memory) buffer. */
    nmea_status_e isMemoryEnabled(const char *msgId, bool *enabled)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      *enabled = msg->_memoryEnabled;
      return NMEA_STATUS_SUCCESS;
    }
    /** @brief Record whether the module has been told to store this message in its internal (memory) buffer. */
    nmea_status_e setMemoryEnabled(const char *msgId, bool enabled)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      msg->_memoryEnabled = enabled;
      return NMEA_STATUS_SUCCESS;
    }

    // A single bool per message - has fresh data arrived since the last time it was reported?
    /**
     * @brief Get whether fresh data has arrived for a registered message since it was last reported.
     *
     * @param msgId The NMEA message identifier to look up.
     * @param queried Out parameter: filled in with the message's moduleQueried flag.
     * @return NMEA_STATUS_SUCCESS on success, NMEA_STATUS_INVALID_ARG if no message is registered under msgId.
     */
    nmea_status_e moduleQueried(const char *msgId, bool *queried)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      *queried = msg->_moduleQueried;
      return NMEA_STATUS_SUCCESS;
    }
    /** @brief Set whether fresh data has arrived for a registered message since it was last reported. */
    nmea_status_e setModuleQueried(const char *msgId, bool queried)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      msg->_moduleQueried = queried;
      return NMEA_STATUS_SUCCESS;
    }

    /**
     * @brief Register (or clear) the user callback function for a registered message.
     *
     * @param msgId The NMEA message identifier to look up.
     * @param callbackPtr Function to call once fresh data is waiting for this message, or
     * nullptr to clear any previously-registered callback.
     * @return NMEA_STATUS_SUCCESS on success, NMEA_STATUS_INVALID_ARG if no message is registered under msgId.
     */
    nmea_status_e setCallback(const char *msgId, void (*callbackPtr)(nmeaCallbackDataCommon_t *))
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      msg->_callbackPtr = callbackPtr;
      return NMEA_STATUS_SUCCESS;
    }

    /**
     * @brief Copy a freshly-received (and already checksum-validated) NMEA sentence into a message's storage.
     *
     * This is the live NMEA dispatch path - DevIridium9604::processNMEA() calls it. It mirrors the NMEA
     * dispatch / ring-buffer logic in GNSS v4 DevUBLOXGNSS::process(): the sentence is copied into
     * _storage (for polling with getNMEA() / getNmeaMessageField()) and, if a callback is registered,
     * into the next free slot of the _callbackStorage ring buffer (for checkCallbacks()). For
     * _numCallbackCopies <= 1 the newest sentence always overwrites the single slot; for multi-slot
     * messages (GSV, GSA, GRS) a full ring drops the new sentence and keeps what is already buffered.
     *
     * Unlike GNSS v4, the copy is always NULL-terminated: at most _messageLength - 1 bytes are copied.
     *
     * @param msgId The NMEA message identifier (e.g. "GGA").
     * @param payload Pointer to the sentence, starting with '$'.
     * @param len Number of bytes in the sentence.
     * @return NMEA_STATUS_SUCCESS on success, NMEA_STATUS_INVALID_ARG if no message is registered
     * under msgId, or NMEA_STATUS_MEM_ERR if storage could not be allocated.
     */
    nmea_status_e storePayload(const char *msgId, const uint8_t *payload, uint16_t len)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      if (!msg->initStorage())
        return NMEA_STATUS_MEM_ERR;
      if (len >= msg->_messageLength)
      {
        debugPrint("nmeaMessageVector::storePayload: msgId ");
        debugPrint(msgId);
        debugPrintln(" is too long! Truncating");
        len = msg->_messageLength - 1;
      }
      memcpy(msg->_storage, payload, len);
      msg->_storage[len] = 0; // NULL-terminate
      msg->_moduleQueried = true; // Mark the data as fresh

      if (msg->_callbackPtr != nullptr)
      {
        if (msg->initCallbackStorage())
        {
          if (msg->_numCallbackCopies <= 1)
          {
            memcpy(msg->_callbackStorage, payload, len);
            msg->_callbackStorage[len] = 0;
            msg->_callbackCount = 1; // head/tail stay at 0 - a degenerate 1-slot ring
          }
          else if (msg->_callbackCount < msg->_numCallbackCopies) // Ring has a free slot
          {
            uint8_t *slot = msg->_callbackStorage + ((uint32_t)msg->_callbackHead * msg->_messageLength);
            memcpy(slot, payload, len);
            slot[len] = 0;
            msg->_callbackHead = (uint8_t)((msg->_callbackHead + 1) % msg->_numCallbackCopies);
            msg->_callbackCount++;
          }
          else
          {
            // ring is full - drop this payload, keep what's already buffered
            debugPrint("nmeaMessageVector::storePayload: msgId ", true); // Important
            debugPrint(msgId, true);
            debugPrintln(" _callbackStorage ring buffer full. Message lost.", true);
          }
        }
      }

      return NMEA_STATUS_SUCCESS;
    }

    // Look up one field of one message by name and fill in 'value'.
    /**
     * @brief Look up one named field of a registered message's live sentence.
     *
     * @param msgId The NMEA message identifier to look up.
     * @param field Name of the field to extract.
     * @param value Out parameter: filled in with the field's text if found.
     * @return NMEA_STATUS_SUCCESS if found, NMEA_STATUS_INVALID_ARG if no message is registered under
     * msgId or the field was not found, or NMEA_STATUS_MEM_ERR if no data has arrived for this message yet.
     */
    nmea_status_e extractValue(const char *msgId, const char *field, sfe_string_t &value)
    {
      nmeaMessage *msg = find(msgId);
      if (msg == nullptr)
        return NMEA_STATUS_INVALID_ARG;
      if (msg->_storage == nullptr)
        return NMEA_STATUS_MEM_ERR; // No data has arrived for this message yet

      return msg->extractFieldFrom(msg->_storage, field, value) ? NMEA_STATUS_SUCCESS : NMEA_STATUS_INVALID_ARG;
    }
  };

} // namespace SparkFun_Iridium_9604
