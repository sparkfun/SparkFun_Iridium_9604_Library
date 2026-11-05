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
 * @file urcHandler.h
 *
 * Support for Unsolicited Result Codes (URCs): the urcHandler base class, the urcHandlerInterface
 * (the parts of DevIridium9604 a handler is allowed to use) and the self-registration machinery.
 *
 * In the original SARA-R5 library, every URC was decoded by one large function: processURCEvent().
 * Adding a URC meant editing processURCEvent() *and* pruneBacklog(). Here, each URC has its own
 * class, in its own header file in src/urcHandlers/. Each class:
 *  - knows its URC prefix (e.g. "+UUSORD:")
 *  - parses the URC parameters in process()
 *  - calls the user's callback (if one has been registered), or calls back into DevIridium9604 via
 *    urcHandlerInterface where the URC needs more AT commands (e.g. reading socket data)
 *  - self-registers, exactly like the GNSS v4 NMEA and UBX message classes do, using
 *    urcRegisterHandler() at the bottom of its header
 *
 * DevIridium9604 owns a urcHandlerVector (see urcHandlerVector.h) which builds one instance of every
 * registered handler. bufferedPoll() / poll() pass each event to urcHandlerVector::processEvent();
 * pruneBacklog() asks urcHandlerVector::isURC() which events to keep.
 *
 * User callbacks are registered with DevIridium9604::setURCCallback(urcPrefix, callback, index) - or
 * with the typed helpers which call it (setSocketReadCallback(), setPingCallback(), etc.). The callback
 * pointer is stored in the handler as a generic function pointer (urcCallback_t) and cast back to the
 * handler's own typed signature when it is called. (Converting a function pointer to another function
 * pointer type and back again is well defined in C++.) This means DevIridium9604 does not need to
 * know the handler class - so a handler header can be commented out of urcHandlerVector.h to save
 * memory without breaking the build.
 *
 * Adding a new URC:
 *  1. Copy one of the handlers in src/urcHandlers/ (e.g. urcUUSOCL.h)
 *  2. Change the class name, the URC prefix, process() and the callback signature
 *  3. Add the header to the list in urcHandlerVector.h - or include it in your own code before the
 *     DevIridium9604 object is defined
 *  4. Register your callback with setURCCallback()
 */

#pragma once

#include "sfe_platform.h"
#include "sfe_ip_address.h"
#include "sfe_debug.h"
#include "Iridium_9604_typedefs.h"
#include <string.h>
#include <vector>

namespace SparkFun_Iridium_9604
{

  // The generic callback pointer type. Each handler casts this back to its own typed callback.
  typedef void (*urcCallback_t)(void); ///< The generic URC callback type. Cast your callback to this for setURCCallback().

  // The maximum number of user callbacks per URC (e.g. +CIEV has three: signal quality, service
  // availability and SV/beam coordinates)
  const uint8_t URC_MAX_CALLBACKS = 3; ///< The maximum number of user callbacks per URC.

  /**
   * @brief urcHandlerInterface: the services DevIridium9604 provides to the URC handlers.
   * DevIridium9604 inherits (implements) this interface.
   */
  class urcHandlerInterface
  {
  public:
    virtual ~urcHandlerInterface() {}

    // Debug printing
    virtual SfeDebugPrint &urcDebug(void) = 0; ///< The debug printer.

    // Sockets
    virtual int urcGetLastSocketProtocol(int socket) = 0;                       ///< IRIDIUM_9604_TCP, IRIDIUM_9604_UDP or 0
    virtual IRIDIUM_9604_error_t urcSocketReadIndication(int socket, int length) = 0;    ///< Read TCP data and pass it to the socket read callback(s)
    virtual IRIDIUM_9604_error_t urcSocketReadIndicationUDP(int socket, int length) = 0; ///< Read UDP data and pass it to the socket read callback(s)
    virtual void urcSocketListenIndication(sfe_ip_address_t localIP, sfe_ip_address_t remoteIP) = 0; ///< Record the IP addresses (lastRemoteIP())

    // GNSS NMEA: process one NMEA sentence ($ to checksum, no CR LF)
    virtual void urcProcessNMEA(const char *sentence, size_t length) = 0; ///< Process one NMEA sentence.

    // Satellite: record the latest +CIEV indicator value (getSatelliteSignalQuality() etc.)
    virtual void urcIndicatorEvent(int indicator, int value) = 0; ///< Record the latest +CIEV indicator value.
  };

  /** @brief The base class for the URC handlers. See the file description for how to add a new URC. */
  class urcHandler
  {
  public:
    urcHandler(void)
    {
      for (uint8_t i = 0; i < URC_MAX_CALLBACKS; i++)
        _callbackPtr[i] = nullptr;
    }
    virtual ~urcHandler(void) {}

    /**
     * @brief Register this handler's identity. Called once, from the subclass's own constructor.
     *
     * @param urcPrefix The URC prefix, including the colon, e.g. "+UUSORD:". Must be permanently lived.
     * @param keepInBacklog If true (the default), pruneBacklog() keeps events containing this URC so
     * they are processed by the next bufferedPoll().
     */
    void addURC(const char *urcPrefix, bool keepInBacklog = true)
    {
      _urcPrefix = urcPrefix;
      _keepInBacklog = keepInBacklog;
    }

    /** @brief Does this object handle this URC prefix? (Exact match, e.g. "+UUSORD:") */
    bool amI(const char *urcPrefix) const
    {
      return ((_urcPrefix != nullptr) && (urcPrefix != nullptr) && (strcmp(_urcPrefix, urcPrefix) == 0));
    }

    /**
     * @brief Does this event contain this handler's URC?
     *
     * @param event The event (one line, CR LF removed).
     * @return Pointer to the first parameter character (the prefix and any spaces skipped), or
     * nullptr if the event does not contain the URC.
     */
    const char *match(const char *event) const
    {
      if ((_urcPrefix == nullptr) || (event == nullptr))
        return nullptr;
      const char *searchPtr = strstr(event, _urcPrefix);
      if (searchPtr == nullptr)
        return nullptr;
      searchPtr += strlen(_urcPrefix); // Move searchPtr to first character - probably a space
      while (*searchPtr == ' ')
        searchPtr++; // Skip spaces
      return searchPtr;
    }

    /**
     * @brief Parse the URC parameters and act on them.
     *
     * @param device The DevIridium9604 services available to the handler.
     * @param params The URC parameters: the text after the URC prefix (and any spaces).
     * @return true if the URC was decoded (and handled), false if the parameters could not be parsed.
     * (Some AT command responses look like URCs - e.g. the response to AT+CREG? - and will fail to
     * parse. processEvent() then tries the remaining handlers.)
     */
    virtual bool process(urcHandlerInterface &device, const char *params) = 0;

    /** @brief Set (or clear, with nullptr) callback 'index' for this URC. */
    bool setCallback(urcCallback_t callback, uint8_t index = 0)
    {
      if (index >= URC_MAX_CALLBACKS)
        return false;
      _callbackPtr[index] = callback;
      return true;
    }

    /** @brief true if callback 'index' has been registered. */
    bool hasCallback(uint8_t index = 0) const
    {
      return ((index < URC_MAX_CALLBACKS) && (_callbackPtr[index] != nullptr));
    }

    const char *_urcPrefix = nullptr;   ///< e.g. "+UUSORD:"
    bool _keepInBacklog = true;         ///< Keep this URC in the backlog for the next bufferedPoll
    urcCallback_t _callbackPtr[URC_MAX_CALLBACKS]; ///< The user's callbacks, stored generically
  };

  // ---------------------------------------------------------------------------------------------
  // Self-registration - mirrors nmeaMessageRegistry (and GNSS v4 ubxMessageRegistry)
  // ---------------------------------------------------------------------------------------------

  /** @brief The registry of URC handler classes - mirrors the GNSS v4 message registries. */
  class urcHandlerRegistry
  {
  public:
    typedef urcHandler *(*urcHandlerFactoryFn)(void); ///< The factory function type.

    /** @brief Get the single, lazily-constructed urcHandlerRegistry instance. */
    static urcHandlerRegistry &get(void)
    {
      static urcHandlerRegistry instance;
      return instance;
    }

    /**
     * @brief Register one URC handler class's factory function, if not already registered.
     *
     * Called by each urcHandlerBuilder\<HandlerType\> at static-initialization time. De-duplicates by
     * function-pointer value: every translation unit which includes a handler header declares its
     * own static builder, but they all share the same (template) factory function.
     */
    void registerHandler(urcHandlerFactoryFn factory)
    {
      for (auto existing : _factories)
        if (existing == factory)
          return; // Already registered (e.g. from another translation unit) - skip
      _factories.push_back(factory);
    }

    /** @brief Construct one instance of every currently-registered URC handler class. */
    void buildAll(std::vector<urcHandler *> &handlers) const
    {
      for (auto factory : _factories)
        handlers.push_back(factory());
    }

  private:
    urcHandlerRegistry(void) {}
    std::vector<urcHandlerFactoryFn> _factories;
  };

  template <typename HandlerType>
  /** @brief Declared (by urcRegisterHandler) at the bottom of each URC handler header. Registers the handler class with the urcHandlerRegistry. */
  class urcHandlerBuilder
  {
  public:
    urcHandlerBuilder(void)
    {
      urcHandlerRegistry::get().registerHandler(&create);
    }

    /** @brief Create one instance of the handler. @return The new handler. */
    static urcHandler *create(void)
    {
      return new HandlerType();
    }
  };

/**
 * @def urcRegisterHandler(kHandler)
 * @brief Declare a file-scope static builder that self-registers a URC handler class.
 *
 * Placed at the bottom of each per-URC header (e.g. urcUUSORD.h), inside namespace SparkFun_Iridium_9604.
 */
#define urcRegisterHandler(kHandler) static urcHandlerBuilder<kHandler> global_##kHandler##Builder;

} // namespace SparkFun_Iridium_9604
