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
 * @file Iridium_9604.cpp
 *
 * Core: construction, begin / init, debug, the AT command engine, polling, URC dispatch, power control.
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 *
 * Changes from the SARA-R5 library:
 *  - the UART is accessed through the IridiumDeviceBus (_sfeBus) instead of _hardSerial / _softSerial
 *  - SoftwareSerial is no longer supported
 *  - the diagnostics use SfeDebugPrint (debugPrint / debugPrintln) instead of _debugPort->print
 *  - processURCEvent() and pruneBacklog() use the self-registering URC handler classes (urcHandlerVector)
 *  - bufferedPoll() keeps an incomplete line for next time, and calls checkCallbacks() for the NMEA callbacks
 *  - the timeouts are wrap-around safe
 */

#include "Iridium_9604.h"
#include <ctype.h> // isprint, isxdigit

using namespace SparkFun_Iridium_9604;

DevIridium9604::DevIridium9604(int powerPin, int resetPin, uint8_t maxInitTries)
{
  _sfeBus = nullptr;
  _baud = 0;
  _resetPin = resetPin;
  _powerPin = powerPin;
  _invertPowerPin = false;
  _maxInitTries = maxInitTries;
  _socketReadCallback = nullptr;
  _socketReadCallbackPlus = nullptr;
  _lastRemoteIP = {0, 0, 0, 0};
  _lastLocalIP = {0, 0, 0, 0};
  for (int i = 0; i < IRIDIUM_9604_NUM_SOCKETS; i++)
    _lastSocketProtocol[i] = 0; // Set to zero initially. Will be set to TCP/UDP by socketOpen etc.
  _autoTimeZoneForBegin = true;
  _bufferedPollReentrant = false;
  _pollReentrant = false;
  _checkCallbacksReentrant = false;
  _iridiumResponseBacklogLength = 0;
  _iridiumRXBuffer = nullptr;
  _pruneBuffer = nullptr;
  _iridiumResponseBacklog = nullptr;
  _partialLine = nullptr;
  _partialLineLength = 0;
  _satelliteSignalQuality = -1;
  _satelliteServiceAvailable = -1;
  _lastSBDSession.moStatus = -1;
  _lastSBDSession.moMSN = -1;
  _lastSBDSession.mtStatus = -1;
  _lastSBDSession.mtMSN = -1;
  _lastSBDSession.mtLength = 0;
  _lastSBDSession.mtQueued = -1;
  _sbdATTimeout = IRIDIUM_9604_SBD_SESSION_DEFAULT_TIMEOUT;
}

DevIridium9604::~DevIridium9604(void)
{
  if (nullptr != _iridiumRXBuffer)
  {
    delete[] _iridiumRXBuffer;
    _iridiumRXBuffer = nullptr;
  }
  if (nullptr != _pruneBuffer)
  {
    delete[] _pruneBuffer;
    _pruneBuffer = nullptr;
  }
  if (nullptr != _iridiumResponseBacklog)
  {
    delete[] _iridiumResponseBacklog;
    _iridiumResponseBacklog = nullptr;
  }
  if (nullptr != _partialLine)
  {
    delete[] _partialLine;
    _partialLine = nullptr;
  }
}

void DevIridium9604::setCommunicationBus(IridiumDeviceBus &theBus)
{
  _sfeBus = &theBus;
}

bool DevIridium9604::begin(unsigned long baud)
{
  if (_sfeBus == nullptr)
  {
    debugPrintln("begin: no communication bus! Call begin(serialPort, baud)");
    return false;
  }

  if (nullptr == _iridiumRXBuffer)
  {
    _iridiumRXBuffer = new char[_RXBuffSize];
    if (nullptr == _iridiumRXBuffer)
    {
      debugPrintln("begin: not enough memory for _iridiumRXBuffer!");
      return false;
    }
  }
  memset(_iridiumRXBuffer, 0, _RXBuffSize);

  if (nullptr == _pruneBuffer)
  {
    _pruneBuffer = new char[_RXBuffSize];
    if (nullptr == _pruneBuffer)
    {
      debugPrintln("begin: not enough memory for _pruneBuffer!");
      return false;
    }
  }
  memset(_pruneBuffer, 0, _RXBuffSize);

  if (nullptr == _iridiumResponseBacklog)
  {
    _iridiumResponseBacklog = new char[_RXBuffSize];
    if (nullptr == _iridiumResponseBacklog)
    {
      debugPrintln("begin: not enough memory for _iridiumResponseBacklog!");
      return false;
    }
  }
  memset(_iridiumResponseBacklog, 0, _RXBuffSize);
  _iridiumResponseBacklogLength = 0;

  if (nullptr == _partialLine)
  {
    _partialLine = new char[_partialLineSize];
    if (nullptr == _partialLine)
    {
      debugPrintln("begin: not enough memory for _partialLine!");
      return false;
    }
  }
  memset(_partialLine, 0, _partialLineSize);
  _partialLineLength = 0;

  IRIDIUM_9604_error_t err;

  err = init(baud);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    return true;
  }
  return false;
}

// Calling this function with nothing sets the debug port to Serial (Arduino) / stdout (ESP-IDF)
// You can also call it with other streams like Serial1, SerialUSB, etc.
void DevIridium9604::enableDebugging(sfe_print_t &debugPort)
{
  _debugSerial.init(debugPort);
  _printDebug = true;
  // Push our debug state onto the NMEA and URC collections - see sfe_debug.h
  nmeaMessages.copyDebugStateFrom(*this);
  urcHandlers.copyDebugStateFrom(*this);
}

void DevIridium9604::disableDebugging(void)
{
  _printDebug = false;
  nmeaMessages.copyDebugStateFrom(*this);
  urcHandlers.copyDebugStateFrom(*this);
}

// Calling this function with nothing sets the debug port to Serial (Arduino) / stdout (ESP-IDF)
// You can also call it with other streams like Serial1, SerialUSB, etc.
void DevIridium9604::enableAtDebugging(sfe_print_t &debugPort)
{
  _debugAtSerial.init(debugPort);
  _printAtDebug = true;
  nmeaMessages.copyDebugStateFrom(*this);
  urcHandlers.copyDebugStateFrom(*this);
}

void DevIridium9604::disableAtDebugging(void)
{
  _printAtDebug = false;
  nmeaMessages.copyDebugStateFrom(*this);
  urcHandlers.copyDebugStateFrom(*this);
}

// This function was originally written by Matthew Menze for the LTE Shield (SARA-R4) library
// See: https://github.com/sparkfun/SparkFun_LTE_Shield_Arduino_Library/pull/8
// It does the same job as ::poll but also processed any 'old' data stored in the backlog first
// It also has a built-in timeout - which ::poll does not
bool DevIridium9604::bufferedPoll(void)
{
  if (_bufferedPollReentrant == true) // Check for reentry (i.e. bufferedPoll has been called from inside a callback)
    return false;

  if ((_iridiumRXBuffer == nullptr) || (_iridiumResponseBacklog == nullptr)) // begin has not been called
    return false;

  _bufferedPollReentrant = true;

  int avail = 0;
  char c = 0;
  bool handled = false;
  unsigned long timeIn = sfe_millis();
  char *event;
  int backlogLen = _iridiumResponseBacklogLength;
  int partialLen = _partialLineLength;

  memset(_iridiumRXBuffer, 0, _RXBuffSize); // Clear _iridiumRXBuffer

  // Is there an incomplete line left over from last time? If there is, it goes first
  if (_partialLineLength > 0)
  {
    memcpy(_iridiumRXBuffer, _partialLine, _partialLineLength);
    avail += _partialLineLength;
    memset(_partialLine, 0, _partialLineSize);
    _partialLineLength = 0;
  }

  // Does the backlog contain any data? If it does, copy it into _iridiumRXBuffer and then clear the backlog
  if (_iridiumResponseBacklogLength > 0)
  {
    // The backlog also logs reads from other tasks like transmitting.
    if (_printDebug == true)
    {
      debugPrint("bufferedPoll: backlog found! backlogLen is ");
      debugPrintln(_iridiumResponseBacklogLength);
    }
    if ((avail + _iridiumResponseBacklogLength) > (_RXBuffSize - 1))
      _iridiumResponseBacklogLength = (_RXBuffSize - 1) - avail;
    memcpy(_iridiumRXBuffer + avail, _iridiumResponseBacklog, _iridiumResponseBacklogLength);
    avail += _iridiumResponseBacklogLength;
    memset(_iridiumResponseBacklog, 0, _RXBuffSize); // Clear the backlog making sure it is NULL-terminated
    _iridiumResponseBacklogLength = 0;
  }

  if ((hwAvailable() > 0) || (backlogLen > 0) || (partialLen > 0)) // If either new data is available, or backlog had data.
  {
    // Check for incoming serial data. Copy it into the backlog

    // Important note:
    // On ESP32, Serial.available only provides an update every ~120 bytes during the reception of long messages:
    // https://gitter.im/espressif/arduino-esp32?at=5e25d6370a1cf54144909c85
    // Be aware that if a long message is being received, the code below will timeout after _rxWindowMillis = 2 millis.
    // At 115200 baud, hwAvailable takes ~120 * 10 / 115200 = 10.4 millis before it indicates that data is being received.
    // Any incomplete line is kept in _partialLine and processed next time.

    while (((sfe_millis() - timeIn) < _rxWindowMillis) && (avail < (_RXBuffSize - 1)))
    {
      if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is NULL
      {
        c = readChar();
        // bufferedPoll is only interested in the URCs.
        // The URCs are all readable.
        // strtok does not like NULL characters.
        // So we need to make sure no NULL characters are added to _iridiumRXBuffer
        if (c == '\0')
          c = '0'; // Convert any NULLs to ASCII Zeros
        _iridiumRXBuffer[avail++] = c;
        timeIn = sfe_millis();
      }
      else
      {
        sfe_yield();
      }
    }

    // _iridiumRXBuffer now contains the partial line (if any), the backlog (if any) and the new serial data (if any)

    // If the data does not end with a CR or LF, the last line is incomplete. Keep it for next time
    // (unless the buffer is full - then we have to process what we have)
    if ((avail > 0) && (avail < (_RXBuffSize - 1)) && (_iridiumRXBuffer[avail - 1] != '\r') && (_iridiumRXBuffer[avail - 1] != '\n'))
    {
      int lineStart = avail - 1;
      while ((lineStart > 0) && (_iridiumRXBuffer[lineStart - 1] != '\r') && (_iridiumRXBuffer[lineStart - 1] != '\n'))
        lineStart--;
      int lineLength = avail - lineStart;
      if (lineLength < _partialLineSize)
      {
        memcpy(_partialLine, &_iridiumRXBuffer[lineStart], lineLength);
        _partialLineLength = lineLength;
        memset(&_iridiumRXBuffer[lineStart], 0, lineLength);
        avail = lineStart;
        if (_printDebug == true)
        {
          debugPrint("bufferedPoll: keeping incomplete line for next time: ");
          debugPrintln(_partialLine);
        }
      }
    }

    // A health warning about strtok:
    // strtok will convert any delimiters it finds ("\r\n" in our case) into NULL characters.
    // Also, be very careful that you do not use strtok within an strtok while loop.
    // The next call of strtok(NULL, ...) in the outer loop will use the pointer saved from the inner loop!
    // In our case, strtok is also used in pruneBacklog, which is called by waitForRespone or sendCommandWithResponse,
    // which is called by the parse functions called by processURCEvent...
    // The solution is to use strtok_r - the reentrant version of strtok

    char *preservedEvent;
    event = strtok_r(_iridiumRXBuffer, "\r\n", &preservedEvent); // Look for an 'event' (_iridiumRXBuffer contains something ending in \r\n)

    if (event != nullptr)
      if (_printDebug == true)
        debugPrintln("bufferedPoll: event(s) found! ===>");

    while (event != nullptr) // Keep going until all events have been processed
    {
      if (_printDebug == true)
      {
        debugPrint("bufferedPoll: start of event: ");
        debugPrintln(event);
      }

      // Process the event. Is it the result of a non-blocking SBD session? If not, is it a URC?
      bool latestHandled = processSBDSessionEvent((const char *)event);
      if (!latestHandled)
        latestHandled = processURCEvent((const char *)event);
      if (latestHandled)
      {
        if ((true == _printAtDebug) && (nullptr != event))
        {
          atDebugPrint(event);
        }
        handled = true; // handled will be true if latestHandled has ever been true
      }
      if ((_iridiumResponseBacklogLength > 0) && ((avail + _iridiumResponseBacklogLength) < _RXBuffSize)) // Has any new data been added to the backlog?
      {
        if (_printDebug == true)
        {
          debugPrintln("bufferedPoll: new backlog added!");
        }
        memcpy(_iridiumRXBuffer + avail, _iridiumResponseBacklog, _iridiumResponseBacklogLength);
        avail += _iridiumResponseBacklogLength;
        memset(_iridiumResponseBacklog, 0, _RXBuffSize); // Clear out the backlog buffer again.
        _iridiumResponseBacklogLength = 0;
      }

      // Walk through any remaining events
      event = strtok_r(nullptr, "\r\n", &preservedEvent);

      if (_printDebug == true)
        debugPrintln("bufferedPoll: end of event"); // Just to denote end of processing event.

      if (event == nullptr)
        if (_printDebug == true)
          debugPrintln("bufferedPoll: <=== end of event(s)!");
    }
  }

  _bufferedPollReentrant = false;

  checkSBDSession(); // Check for an SBD session timeout. Call the SBD callback if the session is complete

  checkCallbacks(); // Call any (NMEA) callbacks which are waiting

  return handled;
} // /bufferedPoll

// Parse incoming URC's - the URC handlers pass the data to the user via the callbacks (if defined)
// See urcHandler.h and urcHandlerVector.h
bool DevIridium9604::processURCEvent(const char *event)
{
  return urcHandlers.processEvent(*this, event);
}

// This is the original poll function.
// It is 'blocking' - it does not return when serial data is available until it receives a `\n`.
// ::bufferedPoll is the new improved version. It processes any data in the backlog and includes a timeout.
bool DevIridium9604::poll(void)
{
  if (_pollReentrant == true) // Check for reentry (i.e. poll has been called from inside a callback)
    return false;

  if (_iridiumRXBuffer == nullptr) // begin has not been called
    return false;

  _pollReentrant = true;

  int avail = 0;
  char c = 0;
  bool handled = false;

  memset(_iridiumRXBuffer, 0, _RXBuffSize); // Clear _iridiumRXBuffer

  if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is NULL
  {
    while ((c != '\n') && (avail < (_RXBuffSize - 1))) // Copy characters into _iridiumRXBuffer. Stop at the first new line
    {
      if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is NULL
      {
        c = readChar();
        _iridiumRXBuffer[avail++] = c;
      }
      else
      {
        sfe_yield();
      }
    }

    // Now search for all supported URC's
    handled = processURCEvent(_iridiumRXBuffer);
    if (handled && (true == _printAtDebug))
    {
      atDebugWrite(_iridiumRXBuffer, avail);
    }
    if ((handled == false) && (strlen(_iridiumRXBuffer) > 2))
    {
      if (_printDebug == true)
      {
        debugPrint("poll: ");
        debugPrintln(_iridiumRXBuffer);
      }
    }
  }

  _pollReentrant = false;

  checkCallbacks(); // Call any (NMEA) callbacks which are waiting

  return handled;
}

// Check if any callbacks are waiting to be processed - from GNSS v4 DevUBLOXGNSS::checkCallbacks()
// The URC callbacks are called immediately, as the URC is processed. The NMEA callbacks are deferred - the
// sentence is copied into the message's callback ring buffer by processNMEA - and are called here.
void DevIridium9604::checkCallbacks(void)
{
  if (_checkCallbacksReentrant == true) // Check for reentry (i.e. checkCallbacks has been called from inside a callback)
    return;

  _checkCallbacksReentrant = true;

  // Generic callback dispatch for every registered NMEA message. Drains every buffered slot for this message,
  // oldest first (FIFO) - most messages have only one slot (_numCallbackCopies == 1), so this runs at most once.
  // GSV, GSA and GRS can have several buffered sentences waiting after a burst of URCs.
  for (auto msg : nmeaMessages.nmeaMessageVectors)
  {
    while ((msg->_callbackPtr != nullptr) && (msg->_callbackCount > 0))
    {
      msg->_callbackReadIndex = msg->_callbackTail; // Tell the getters which slot this firing reads
      nmeaCallbackDataCommon_t commonData;
      memcpy(commonData.msgId, msg->_msgId, 4); // Copy the three char ID plus the NULL
      commonData.messagePtr = msg;
      msg->_callbackPtr(&commonData); // Call the callback
      if (msg->_numCallbackCopies > 1)
        msg->_callbackTail = (uint8_t)((msg->_callbackTail + 1) % msg->_numCallbackCopies);
      msg->_callbackCount--; // One fewer fresh slot waiting
    }
  }

  _checkCallbacksReentrant = false;
}

bool DevIridium9604::setURCCallback(const char *urcPrefix, urcCallback_t callback, uint8_t index)
{
  bool success = urcHandlers.setCallback(urcPrefix, callback, index);
  if (!success)
  {
    debugPrint("setURCCallback: no handler is registered for ");
    debugPrintln(urcPrefix);
  }
  return success;
}

void DevIridium9604::setSocketListenCallback(void (*socketListenCallback)(int, sfe_ip_address_t, unsigned int, int, sfe_ip_address_t, unsigned int))
{
  setURCCallback(IRIDIUM_9604_LISTEN_SOCKET_URC, (urcCallback_t)socketListenCallback);
}

void DevIridium9604::setSocketReadCallback(void (*socketReadCallback)(int, sfe_string_t))
{
  _socketReadCallback = socketReadCallback; // Shared by +UUSORD and +UUSORF - stored here
}

void DevIridium9604::setSocketReadCallbackPlus(void (*socketReadCallbackPlus)(int, const char *, int, sfe_ip_address_t, int)) // socket, data, length, remoteAddress, remotePort
{
  _socketReadCallbackPlus = socketReadCallbackPlus; // Shared by +UUSORD and +UUSORF - stored here
}

void DevIridium9604::setSocketCloseCallback(void (*socketCloseCallback)(int))
{
  setURCCallback(IRIDIUM_9604_CLOSE_SOCKET_URC, (urcCallback_t)socketCloseCallback);
}

void DevIridium9604::setGpsReadCallback(void (*gpsRequestCallback)(ClockData time,
                                                                   PositionData gps, SpeedData spd, unsigned long uncertainty))
{
  setURCCallback(IRIDIUM_9604_GNSS_REQUEST_LOCATION_URC, (urcCallback_t)gpsRequestCallback);
}

void DevIridium9604::setSIMstateReportCallback(void (*simStateReportCallback)(IRIDIUM_9604_sim_states_t state))
{
  setURCCallback(IRIDIUM_9604_SIM_STATE_URC, (urcCallback_t)simStateReportCallback);
}

void DevIridium9604::setGNSSAidingCallback(void (*gnssAidingCallback)(int aidMode, int result))
{
  setURCCallback(IRIDIUM_9604_GNSS_ASSISTED_IND_URC, (urcCallback_t)gnssAidingCallback);
}

void DevIridium9604::setPingCallback(void (*pingRequestCallback)(int retry, int p_size, sfe_string_t remote_hostname, sfe_ip_address_t ip, int ttl, long rtt))
{
  setURCCallback(IRIDIUM_9604_PING_COMMAND_URC, (urcCallback_t)pingRequestCallback);
}

void DevIridium9604::setHTTPCommandCallback(void (*httpCommandRequestCallback)(int profile, int command, int result))
{
  setURCCallback(IRIDIUM_9604_HTTP_COMMAND_URC, (urcCallback_t)httpCommandRequestCallback);
}

void DevIridium9604::setMQTTCommandCallback(void (*mqttCommandRequestCallback)(int command, int result))
{
  setURCCallback(IRIDIUM_9604_MQTT_COMMAND_URC, (urcCallback_t)mqttCommandRequestCallback);
}

void DevIridium9604::setFTPCommandCallback(void (*ftpCommandRequestCallback)(int command, int result))
{
  setURCCallback(IRIDIUM_9604_FTP_COMMAND_URC, (urcCallback_t)ftpCommandRequestCallback);
}

IRIDIUM_9604_error_t DevIridium9604::setRegistrationCallback(void (*registrationCallback)(IRIDIUM_9604_registration_status_t status, unsigned int lac, unsigned int ci, int Act))
{
  setURCCallback(IRIDIUM_9604_REGISTRATION_STATUS_URC, (urcCallback_t)registrationCallback);

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_REGISTRATION_STATUS) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_REGISTRATION_STATUS, 2 /*enable URC with location*/);
  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                                     nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setEpsRegistrationCallback(void (*registrationCallback)(IRIDIUM_9604_registration_status_t status, unsigned int tac, unsigned int ci, int Act))
{
  setURCCallback(IRIDIUM_9604_EPSREGISTRATION_STATUS_URC, (urcCallback_t)registrationCallback);

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_EPSREGISTRATION_STATUS) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_EPSREGISTRATION_STATUS, 2 /*enable URC with location*/);
  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                                     nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

size_t DevIridium9604::write(uint8_t c)
{
  return hwWrite(c);
}

size_t DevIridium9604::write(const char *str)
{
  return hwPrint(str);
}

size_t DevIridium9604::write(const char *buffer, size_t size)
{
  return hwWriteData(buffer, size);
}

// The URC handler interface - see urcHandler.h

int DevIridium9604::urcGetLastSocketProtocol(int socket)
{
  if ((socket < 0) || (socket >= IRIDIUM_9604_NUM_SOCKETS))
    return 0;
  return _lastSocketProtocol[socket];
}

void DevIridium9604::urcSocketListenIndication(sfe_ip_address_t localIP, sfe_ip_address_t remoteIP)
{
  _lastLocalIP = localIP;
  _lastRemoteIP = remoteIP;
}

void DevIridium9604::urcIndicatorEvent(int indicator, int value)
{
  if (indicator == IRIDIUM_9604_CIEV_SIGNAL_QUALITY)
    _satelliteSignalQuality = value;
  else if (indicator == IRIDIUM_9604_CIEV_SERVICE_AVAILABILITY)
    _satelliteServiceAvailable = value;
}

IRIDIUM_9604_error_t DevIridium9604::at(void)
{
  IRIDIUM_9604_error_t err;

  err = sendCommandWithResponse(nullptr, IRIDIUM_9604_RESPONSE_OK, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::reset(void)
{
  IRIDIUM_9604_error_t err;

  // In the satellite RAT, the 9604 only accepts AT+CFUN=16 from minimum functionality (AT+CFUN=0)
  err = functionality(MINIMUM_FUNCTIONALITY);
  if ((err != IRIDIUM_9604_ERROR_SUCCESS) && (_printDebug == true))
    debugPrintln("reset: could not set minimum functionality. Trying the reset anyway");

  err = functionality(SILENT_RESET_WITH_SIM);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    // Reset will set the baud rate back to 115200
    //beginSerial(9600);
    // The original SARA-R5 library waited here forever. Give up after IRIDIUM_9604_RESET_TIMEOUT
    err = IRIDIUM_9604_ERROR_INVALID;
    unsigned long startTime = sfe_millis();
    while ((err != IRIDIUM_9604_ERROR_SUCCESS) && ((sfe_millis() - startTime) < IRIDIUM_9604_RESET_TIMEOUT))
    {
      beginSerial(IRIDIUM_9604_DEFAULT_BAUD_RATE);
      setBaud(_baud);
      beginSerial(_baud);
      err = at();
    }
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
    {
      if (_printDebug == true)
        debugPrintln("reset: the module did not respond after the reset");
      return IRIDIUM_9604_ERROR_NO_RESPONSE;
    }
    return init(_baud);
  }
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::modulePowerOff(void)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_POWER_OFF) + 6);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  sprintf(command, "%s", IRIDIUM_9604_COMMAND_POWER_OFF);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_POWER_OFF_TIMEOUT);

  free(command);
  return err;
}

void DevIridium9604::modulePowerOn(void)
{
  if (havePowerOnPin())
  {
    powerOn();
  }
  else
  {
    if (_printDebug == true)
      debugPrintln("modulePowerOn: not supported. No power pin or power pin write callback.");
  }
}





// Send a custom command with an expected (potentially partial) response, store entire response
IRIDIUM_9604_error_t DevIridium9604::sendCustomCommandWithResponse(const char *command, const char *expectedResponse,
                                                       char *responseDest, unsigned long commandTimeout, bool at)
{
  // Assume the user has allocated enough storage for any response. Set destSize to 32766.
  return sendCommandWithResponse(command, expectedResponse, responseDest, commandTimeout, 32766, at);
}

IRIDIUM_9604_error_t DevIridium9604::autobaud(unsigned long desiredBaud)
{
  IRIDIUM_9604_error_t err = IRIDIUM_9604_ERROR_INVALID;
  int b = 0;

  while ((err != IRIDIUM_9604_ERROR_SUCCESS) && (b < NUM_SUPPORTED_BAUD))
  {
    beginSerial(IRIDIUM_9604_SUPPORTED_BAUD[b++]);
    setBaud(desiredBaud);
    beginSerial(desiredBaud);
    err = at();
  }
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    beginSerial(desiredBaud);
  }
  return err;
}


/////////////
// Private //
/////////////

IRIDIUM_9604_error_t DevIridium9604::init(unsigned long baud,
                                          DevIridium9604::IRIDIUM_9604_init_type_t initType)
{
  int retries = _maxInitTries;
  IRIDIUM_9604_error_t err = IRIDIUM_9604_ERROR_SUCCESS;

  beginSerial(baud);

  do
  {
    if (_printDebug == true)
      debugPrintln("init: Begin module init.");

    if (initType == IRIDIUM_9604_INIT_AUTOBAUD)
    {
      if (_printDebug == true)
        debugPrintln("init: Attempting autobaud connection to module.");

      err = autobaud(baud);

      if (err != IRIDIUM_9604_ERROR_SUCCESS)
      {
        initType = IRIDIUM_9604_INIT_RESET;
      }
    }
    else if (initType == IRIDIUM_9604_INIT_RESET)
    {
      if (_printDebug == true)
        debugPrintln("init: Power cycling module.");

      powerOff();
      sfe_delay(IRIDIUM_9604_POWER_OFF_PULSE_PERIOD);
      powerOn();
      beginSerial(baud);
      sfe_delay(2000);

      err = at();
      if (err != IRIDIUM_9604_ERROR_SUCCESS)
      {
        initType = IRIDIUM_9604_INIT_AUTOBAUD;
      }
    }
    if (err == IRIDIUM_9604_ERROR_SUCCESS)
    {
      err = enableEcho(false); // = disableEcho
      if (err != IRIDIUM_9604_ERROR_SUCCESS)
      {
        if (_printDebug == true)
          debugPrintln("init: Module failed echo test.");
        initType = IRIDIUM_9604_INIT_AUTOBAUD;
      }
    }
  } while ((retries--) && (err != IRIDIUM_9604_ERROR_SUCCESS));

  // we tried but seems failed
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
      debugPrintln("init: Module failed to init. Exiting.");
    return (IRIDIUM_9604_ERROR_NO_RESPONSE);
  }

  if (_printDebug == true)
    debugPrintln("init: Module responded successfully.");

  _baud = baud;
  setErrorReporting(2); // Verbose errors: "+CME ERROR: <err>". See getLastErrorText()
  setGpioMode(GPIO1, NETWORK_STATUS); // In the satellite RAT, the network status indication shows the service availability
  //setGpioMode(GPIO2, GNSS_SUPPLY_ENABLE);
  setGpioMode(GPIO6, TIME_PULSE_OUTPUT);

  // The cellular-only commands (SMS, time zone, sockets) return "+CME ERROR: Wrong RAT" in the satellite RAT
  if (getRAT() == IRIDIUM_9604_RAT_SATELLITE)
  {
    if (_printDebug == true)
      debugPrintln("init: satellite RAT selected. Skipping the cellular configuration.");
  }
  else
  {
    setSMSMessageFormat(IRIDIUM_9604_MESSAGE_FORMAT_TEXT);
    autoTimeZone(_autoTimeZoneForBegin);
    // Close any sockets left open - e.g. by a previous run of the code, before the host was reset.
    // The 9604 cannot list its open sockets (the AT+USOCR? read command is not supported), so try each one.
    // Closing a socket which is not open returns "+CME ERROR: operation not allowed". That is expected here,
    // so the debug messages for each close are suppressed, and a single summary is printed instead
    bool printDebug = _printDebug;
    _printDebug = false;
    int socketsClosed = 0;
    for (int i = 0; i < IRIDIUM_9604_NUM_SOCKETS; i++)
    {
      if (socketClose(i, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT) == IRIDIUM_9604_ERROR_SUCCESS)
        socketsClosed++;
    }
    _printDebug = printDebug;
    if (_printDebug == true)
    {
      debugPrint("init: open sockets closed: ");
      debugPrintln(socketsClosed);
    }
  }

  return IRIDIUM_9604_ERROR_SUCCESS;
}

void DevIridium9604::invertPowerPin(bool invert)
{
  _invertPowerPin = invert;
}

// Write the PWR_ON pin. state is the level the 9604 pin should see: false = low (asserted); true = released.
// The 9604 PWR_ON input must not be driven high by an external device (absolute maximum 1.65 V): the GPIO pin
// is released (made an input) instead. With invertPowerPin (e.g. a FET between the GPIO and PWR_ON), the GPIO
// is driven high to assert, and released (input) to release.
void DevIridium9604::writePowerOnPin(bool state)
{
  if (_powerOnPinWriteCallback != nullptr)
  {
    _powerOnPinWriteCallback(state);
    return;
  }
  if (_powerPin < 0)
    return;
  if (state) // Release
    sfe_pin_input(_powerPin); // Return to high-impedance, rely on (e.g.) the module's internal pull-up
  else // Assert
  {
    sfe_pin_write(_powerPin, _invertPowerPin); // Set the pin state before making it an output
    sfe_pin_output(_powerPin);
    sfe_pin_write(_powerPin, _invertPowerPin);
  }
}

// Write the RESET_N pin. state is the level the 9604 pin should see: false = low (asserted); true = released.
// The 9604 RESET_N input must not be driven high by an external device: the GPIO pin is released (made an input) instead.
void DevIridium9604::writeResetPin(bool state)
{
  if (_resetPinWriteCallback != nullptr)
  {
    _resetPinWriteCallback(state);
    return;
  }
  if (_resetPin < 0)
    return;
  if (state) // Release
    sfe_pin_input(_resetPin); // Return to high-impedance, rely on the module's internal pull-up
  else // Assert
  {
    sfe_pin_write(_resetPin, false); // Set the pin state before making it an output
    sfe_pin_output(_resetPin);
    sfe_pin_write(_resetPin, false);
  }
}

// Do a graceful power off. Hold the PWR_ON pin low for IRIDIUM_9604_POWER_OFF_PULSE_PERIOD
// Note: +CPWROFF () is preferred to this.
void DevIridium9604::powerOff(void)
{
  if (havePowerOnPin())
  {
    writePowerOnPin(false); // Pull PWR_ON low
    sfe_delay(IRIDIUM_9604_POWER_OFF_PULSE_PERIOD);
    writePowerOnPin(true); // Release PWR_ON
    if (_printDebug == true)
      debugPrintln("powerOff: complete");
  }
}

void DevIridium9604::powerOn(void)
{
  if (havePowerOnPin())
  {
    writePowerOnPin(false); // Pull PWR_ON low
    sfe_delay(IRIDIUM_9604_POWER_ON_PULSE_PERIOD);
    writePowerOnPin(true); // Release PWR_ON
    //sfe_delay(2000);        // Do this in init. Wait before sending AT commands to module. 100 is too short.
    if (_printDebug == true)
      debugPrintln("powerOn: complete");
  }
}

// Reset (reboot) the module: an abrupt software reset. Hold RESET_N low for IRIDIUM_9604_RESET_PULSE_PERIOD
void DevIridium9604::hwReset(void)
{
  if (haveResetPin())
  {
    writeResetPin(false); // Pull RESET_N low
    sfe_delay(IRIDIUM_9604_RESET_PULSE_PERIOD);
    writeResetPin(true); // Release RESET_N
    if (_printDebug == true)
      debugPrintln("hwReset: complete");
  }
  else if (_printDebug == true)
    debugPrintln("hwReset: not supported. No reset pin or reset pin write callback.");
}

// Abrupt emergency hardware shutdown. Hold PWR_ON low for IRIDIUM_9604_EMERGENCY_SHUTDOWN_PULSE_PERIOD
void DevIridium9604::hwEmergencyShutdown(void)
{
  if (havePowerOnPin())
  {
    writePowerOnPin(false); // Pull PWR_ON low
    sfe_delay(IRIDIUM_9604_EMERGENCY_SHUTDOWN_PULSE_PERIOD);
    writePowerOnPin(true); // Release PWR_ON
    if (_printDebug == true)
      debugPrintln("hwEmergencyShutdown: complete");
  }
  else if (_printDebug == true)
    debugPrintln("hwEmergencyShutdown: not supported. No power pin or power pin write callback.");
}

IRIDIUM_9604_error_t DevIridium9604::setClock(uint8_t y, uint8_t mo, uint8_t d,
                                              uint8_t h, uint8_t min, uint8_t s, int8_t tz)
{
  // Convert y,mo,d,h,min,s,tz into a string
  // Some platforms don't support sprintf correctly (for %02d or %+02d) so we need to build the string manually
  // Format is "yy/MM/dd,hh:mm:ss+TZ"
  // TZ can be +/- and is in increments of 15 minutes (not hours)

  char theTime[24];
  int tzAbs = (tz < 0) ? (0 - (int)tz) : (int)tz;
  int i = 0;
  theTime[i++] = '0' + ((y / 10) % 10);
  theTime[i++] = '0' + (y % 10);
  theTime[i++] = '/';
  theTime[i++] = '0' + ((mo / 10) % 10);
  theTime[i++] = '0' + (mo % 10);
  theTime[i++] = '/';
  theTime[i++] = '0' + ((d / 10) % 10);
  theTime[i++] = '0' + (d % 10);
  theTime[i++] = ',';
  theTime[i++] = '0' + ((h / 10) % 10);
  theTime[i++] = '0' + (h % 10);
  theTime[i++] = ':';
  theTime[i++] = '0' + ((min / 10) % 10);
  theTime[i++] = '0' + (min % 10);
  theTime[i++] = ':';
  theTime[i++] = '0' + ((s / 10) % 10);
  theTime[i++] = '0' + (s % 10);
  theTime[i++] = (tz < 0) ? '-' : '+';
  theTime[i++] = '0' + ((tzAbs / 10) % 10);
  theTime[i++] = '0' + (tzAbs % 10);
  theTime[i] = 0;

  return (setClock(sfe_string_t(theTime)));
}

IRIDIUM_9604_error_t DevIridium9604::waitForResponse(const char *expectedResponse, const char *expectedError, uint16_t timeout)
{
  unsigned long timeIn;
  bool found = false;
  bool error = false;
  int responseIndex = 0, errorIndex = 0;

  flushPartialLineToBacklog(); // Keep the backlog in order

  timeIn = sfe_millis();

  int responseLen = (int)strlen(expectedResponse);
  int errorLen = (int)strlen(expectedError);

  extendedErrorReset();

  while ((!found) && ((sfe_millis() - timeIn) < timeout))
  {
    if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is nullptr
    {
      char c = readChar();
      if ((responseIndex < responseLen) && (c == expectedResponse[responseIndex]))
      {
        if (++responseIndex == responseLen)
        {
          found = true;
        }
      }
      else
      {
        responseIndex = ((responseIndex < responseLen) && (c == expectedResponse[0])) ? 1 : 0;
      }
      if ((errorIndex < errorLen) && (c == expectedError[errorIndex]))
      {
        if (++errorIndex == errorLen)
        {
          error = true;
          found = true;
        }
      }
      else
      {
        errorIndex = ((errorIndex < errorLen) && (c == expectedError[0])) ? 1 : 0;
      }
      if (extendedErrorCheck(c)) // +CME ERROR: <err> or +CMS ERROR: <err>
      {
        error = true;
        found = true;
      }
      //_iridiumResponseBacklog holds the backlog of any events
      // that came in while waiting for response. To be processed later within bufferedPoll().
      // Note: the expectedResponse or expectedError will also be added to the backlog.
      // The backlog is only used by bufferedPoll to process the URCs - which are all readable.
      // bufferedPoll uses strtok - which does not like nullptr characters.
      // So let's make sure no NULLs end up in the backlog!
      addToBacklog(c);
    }
    else
    {
      sfe_yield();
    }
  }

  pruneBacklog(); // Prune any incoming non-actionable URC's and responses/errors from the backlog

  if (found == true)
  {
    if (true == _printAtDebug)
    {
      atDebugPrint((error == true) ? expectedError : expectedResponse);
    }

    if ((error == true) && (_lastErrorTextLength > 0) && (_printDebug == true))
    {
      debugPrint("waitForResponse: error: ");
      debugPrintln(_lastErrorText);
    }

    return (error == true) ? IRIDIUM_9604_ERROR_ERROR : IRIDIUM_9604_ERROR_SUCCESS;
  }

  return IRIDIUM_9604_ERROR_NO_RESPONSE;
}

IRIDIUM_9604_error_t DevIridium9604::sendCommandWithResponse(
    const char *command, const char *expectedResponse, char *responseDest,
    unsigned long commandTimeout, int destSize, bool at)
{
  bool found = false;
  bool error = false;
  int responseIndex = 0;
  int errorIndex = 0;
  int destIndex = 0;
  unsigned int charsRead = 0;
  int responseLen = 0;
  int errorLen = 0;
  const char *expectedError = nullptr;
  const bool printResponse = true; // Print the full response when debugging is enabled
  bool printedSomething = false;

  if (_sbdState != IRIDIUM_9604_SBD_STATE_IDLE) // A non-blocking SBD session is in progress. The module can not accept commands
  {
    if (_printDebug == true)
    {
      debugPrint("sendCommandWithResponse: an SBD session is in progress. Ignoring: ");
      debugPrintln(command);
    }
    return IRIDIUM_9604_ERROR_SBD_BUSY;
  }

  if (_printDebug == true)
  {
    debugPrint("sendCommandWithResponse: Command: ");
    debugPrintln((command == nullptr) ? "" : command);
  }

  extendedErrorReset();
  sendCommand(command, at); // Sending command needs to dump data to backlog buffer as well.
  unsigned long timeIn = sfe_millis();
  if (IRIDIUM_9604_RESPONSE_OK_OR_ERROR == expectedResponse)
  {
    expectedResponse = IRIDIUM_9604_RESPONSE_OK;
    expectedError = IRIDIUM_9604_RESPONSE_ERROR;
    responseLen = sizeof(IRIDIUM_9604_RESPONSE_OK) - 1;
    errorLen = sizeof(IRIDIUM_9604_RESPONSE_ERROR) - 1;
  }
  else
  {
    responseLen = (int)strlen(expectedResponse);
  }

  while ((!found) && ((sfe_millis() - timeIn) < commandTimeout))
  {
    if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is nullptr
    {
      char c = readChar();
      if ((printResponse) && (_printDebug == true))
      {
        if (printedSomething == false)
        {
          debugPrint("sendCommandWithResponse: Response: ");
          printedSomething = true;
        }
        // Print non-printable characters (e.g. binary file contents) as '.' - so they do not upset the terminal
        debugWrite((isprint((unsigned char)c) || (c == '\r') || (c == '\n') || (c == '\t')) ? c : '.');
      }
      if (responseDest != nullptr)
      {
        if (destIndex < destSize) // Only add this char to response if there is room for it
          responseDest[destIndex] = c;
        destIndex++;
        if (destIndex == destSize)
        {
          if (_printDebug == true)
          {
            if ((printResponse) && (printedSomething))
              debugPrintln();
            debugPrint("sendCommandWithResponse: Panic! responseDest is full!");
            if ((printResponse) && (printedSomething))
              debugPrint("sendCommandWithResponse: Ignored response: ");
          }
        }
      }
      charsRead++;
      if ((errorIndex < errorLen) && (c == expectedError[errorIndex]))
      {
        if (++errorIndex == errorLen)
        {
          error = true;
          found = true;
        }
      }
      else
      {
        errorIndex = ((errorIndex < errorLen) && (c == expectedError[0])) ? 1 : 0;
      }
      if (extendedErrorCheck(c)) // +CME ERROR: <err> or +CMS ERROR: <err>
      {
        error = true;
        found = true;
      }
      if ((responseIndex < responseLen) && (c == expectedResponse[responseIndex]))
      {
        if (++responseIndex == responseLen)
        {
          found = true;
        }
      }
      else
      {
        responseIndex = ((responseIndex < responseLen) && (c == expectedResponse[0])) ? 1 : 0;
      }
      //_iridiumResponseBacklog holds the backlog of any events
      // that came in while waiting for response. To be processed later within bufferedPoll().
      // Note: the expectedResponse or expectedError will also be added to the backlog
      // The backlog is only used by bufferedPoll to process the URCs - which are all readable.
      // bufferedPoll uses strtok - which does not like NULL characters.
      // So let's make sure no NULLs end up in the backlog!
      addToBacklog(c);
    }
    else
    {
      sfe_yield();
    }
  }

  if (_printDebug == true)
    if ((printResponse) && (printedSomething))
      debugPrintln();

  pruneBacklog(); // Prune any incoming non-actionable URC's and responses/errors from the backlog

  if (found)
  {
    if ((true == _printAtDebug) && ((nullptr != responseDest) || (nullptr != expectedResponse)))
    {
      atDebugPrint((nullptr != responseDest) ? responseDest : expectedResponse);
    }
    return error ? IRIDIUM_9604_ERROR_ERROR : IRIDIUM_9604_ERROR_SUCCESS;
  }
  else if (charsRead == 0)
  {
    return IRIDIUM_9604_ERROR_NO_RESPONSE;
  }
  else
  {
    if ((true == _printAtDebug) && (nullptr != responseDest))
    {
      atDebugPrint(responseDest);
    }
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }
}

void DevIridium9604::sendCommand(const char *command, bool at)
{
  flushPartialLineToBacklog(); // Keep the backlog in order

  // Check for incoming serial data. Copy it into the backlog

  // Important note:
  // On ESP32, Serial.available only provides an update every ~120 bytes during the reception of long messages:
  // https://gitter.im/espressif/arduino-esp32?at=5e25d6370a1cf54144909c85
  // Be aware that if a long message is being received, the code below will timeout after _rxWindowMillis = 2 millis.
  // At 115200 baud, hwAvailable takes ~120 * 10 / 115200 = 10.4 millis before it indicates that data is being received.

  unsigned long timeIn = sfe_millis();
  if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is NULL
  {
    while (((sfe_millis() - timeIn) < _rxWindowMillis) && (_iridiumResponseBacklogLength < _RXBuffSize)) // May need to escape on newline?
    {
      if (hwAvailable() > 0) // hwAvailable can return -1 if the serial port is NULL
      {
        //_iridiumResponseBacklog holds the backlog of any events
        // that came in while waiting for response. To be processed later within bufferedPoll().
        // Note: the expectedResponse or expectedError will also be added to the backlog
        // The backlog is only used by bufferedPoll to process the URCs - which are all readable.
        // bufferedPoll uses strtok - which does not like NULL characters.
        // So let's make sure no NULL characters end up in the backlog!
        addToBacklog(readChar());
        timeIn = sfe_millis();
      }
      else
      {
        sfe_yield();
      }
    }
  }

  // Now send the command
  if (at)
  {
    hwPrint(IRIDIUM_9604_COMMAND_AT);
    hwPrint(command);
    hwPrint("\r\n");
  }
  else
  {
    hwPrint(command);
  }
}

// Add one character to the backlog. NULLs are converted to ASCII '0' - see the strtok comments in bufferedPoll
void DevIridium9604::addToBacklog(char c)
{
  if (_iridiumResponseBacklog == nullptr)
    return;
  if (_iridiumResponseBacklogLength < (_RXBuffSize - 1)) // Don't overflow the buffer. Leave room for the NULL
  {
    if (c == '\0')
      _iridiumResponseBacklog[_iridiumResponseBacklogLength++] = '0'; // Change NULLs to ASCII Zeros
    else
      _iridiumResponseBacklog[_iridiumResponseBacklogLength++] = c;
  }
}

// If bufferedPoll has kept an incomplete line, move it into the backlog. Called before we read any more
// serial data outside of bufferedPoll, so the rest of the line follows it in the backlog
void DevIridium9604::flushPartialLineToBacklog(void)
{
  if ((_partialLine == nullptr) || (_partialLineLength == 0))
    return;
  for (int i = 0; i < _partialLineLength; i++)
    addToBacklog(_partialLine[i]);
  memset(_partialLine, 0, _partialLineSize);
  _partialLineLength = 0;
}

IRIDIUM_9604_error_t DevIridium9604::parseSocketReadIndication(int socket, int length)
{
  IRIDIUM_9604_error_t err;
  char *readDest;

  if ((socket < 0) || (length < 0))
  {
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  // Return now if both callbacks pointers are nullptr - otherwise the data will be read and lost!
  if ((_socketReadCallback == nullptr) && (_socketReadCallbackPlus == nullptr))
    return IRIDIUM_9604_ERROR_INVALID;

  readDest = iridium_calloc_char(length + 1);
  if (readDest == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  int bytesRead;
  err = socketRead(socket, length, readDest, &bytesRead);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(readDest);
    return err;
  }

  if (_socketReadCallback != nullptr)
  {
    sfe_string_t dataAsString = ""; // Create an empty string
    // Copy the data from readDest into the string in a binary-compatible way
    // Important Note: some implementations of String concat, like the one on ESP32, are binary-compatible.
    // But some, like SAMD, are not. They use strlen or strcpy internally - which don't like \0's.
    // The only true binary-compatible solution is to use socketReadCallbackPlus...
    for (int i = 0; i < bytesRead; i++)
      dataAsString += readDest[i];
    _socketReadCallback(socket, dataAsString);
  }

  if (_socketReadCallbackPlus != nullptr)
  {
    sfe_ip_address_t dummyAddress = {0, 0, 0, 0};
    int dummyPort = 0;
    _socketReadCallbackPlus(socket, (const char *)readDest, bytesRead, dummyAddress, dummyPort);
  }

  free(readDest);
  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::parseSocketReadIndicationUDP(int socket, int length)
{
  IRIDIUM_9604_error_t err;
  char *readDest;
  sfe_ip_address_t remoteAddress = {0, 0, 0, 0};
  int remotePort = 0;

  if ((socket < 0) || (length < 0))
  {
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  // Return now if both callbacks pointers are nullptr - otherwise the data will be read and lost!
  if ((_socketReadCallback == nullptr) && (_socketReadCallbackPlus == nullptr))
    return IRIDIUM_9604_ERROR_INVALID;

  readDest = iridium_calloc_char(length + 1);
  if (readDest == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  int bytesRead;
  err = socketReadUDP(socket, length, readDest, &remoteAddress, &remotePort, &bytesRead);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(readDest);
    return err;
  }

  if (_socketReadCallback != nullptr)
  {
    sfe_string_t dataAsString = ""; // Create an empty string
    // Important Note: some implementations of String concat, like the one on ESP32, are binary-compatible.
    // But some, like SAMD, are not. They use strlen or strcpy internally - which don't like \0's.
    // The only true binary-compatible solution is to use socketReadCallbackPlus...
    for (int i = 0; i < bytesRead; i++) // Copy the data from readDest into the string in a binary-compatible way
      dataAsString += readDest[i];
    _socketReadCallback(socket, dataAsString);
  }

  if (_socketReadCallbackPlus != nullptr)
  {
    _socketReadCallbackPlus(socket, (const char *)readDest, bytesRead, remoteAddress, remotePort);
  }

  free(readDest);
  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::parseSocketListenIndication(int listeningSocket, sfe_ip_address_t localIP, unsigned int listeningPort, int socket, sfe_ip_address_t remoteIP, unsigned int port)
{
  (void)listeningSocket;
  (void)listeningPort;
  (void)socket;
  (void)port;
  _lastLocalIP = localIP;
  _lastRemoteIP = remoteIP;
  // The socket listen callback is called by the +UUSOLI URC handler - see urcHandlers/urcUUSOLI.h
  return IRIDIUM_9604_ERROR_SUCCESS;
}

// UART functions - these use the IridiumDeviceBus

size_t DevIridium9604::hwPrint(const char *s)
{
  if (s == nullptr)
    return 0;
  if (true == _printAtDebug)
  {
    atDebugPrint(s);
  }
  if (_sfeBus != nullptr)
  {
    return _sfeBus->writeBytes((const uint8_t *)s, strlen(s));
  }
  return (size_t)0;
}

size_t DevIridium9604::hwWriteData(const char *buff, int len)
{
  if ((buff == nullptr) || (len <= 0))
    return 0;
  if (true == _printAtDebug)
  {
    atDebugWrite(buff, len);
  }
  if (_sfeBus != nullptr)
  {
    return _sfeBus->writeBytes((const uint8_t *)buff, (size_t)len);
  }
  return (size_t)0;
}

size_t DevIridium9604::hwWrite(const char c)
{
  if (true == _printAtDebug)
  {
    atDebugWrite(c);
  }
  if (_sfeBus != nullptr)
  {
    return _sfeBus->writeBytes((const uint8_t *)&c, 1);
  }
  return (size_t)0;
}

int DevIridium9604::readAvailable(char *inString)
{
  int len = 0;

  if (_sfeBus != nullptr)
  {
    while (_sfeBus->available())
    {
      uint8_t c;
      if (_sfeBus->readBytes(&c, 1) != 1)
        break;
      if (inString != nullptr)
      {
        inString[len++] = (char)c;
      }
    }
    if (inString != nullptr)
    {
      inString[len] = 0;
    }
  }

  return len;
}

char DevIridium9604::readChar(void)
{
  uint8_t ret = 0;

  if (_sfeBus != nullptr)
  {
    _sfeBus->readBytes(&ret, 1);
  }

  return (char)ret;
}

int DevIridium9604::hwAvailable(void)
{
  if (_sfeBus != nullptr)
  {
    return _sfeBus->available();
  }

  return -1;
}

void DevIridium9604::beginSerial(unsigned long baud)
{
  sfe_delay(100);
  if (_sfeBus != nullptr)
  {
    _sfeBus->setBaudRate(baud);
  }
  sfe_delay(100);
}

char *DevIridium9604::iridium_calloc_char(size_t num)
{
  return (char *)calloc(num, sizeof(char));
}

void DevIridium9604::extendedErrorReset(void)
{
  _cmeErrorIndex = 0;
  _cmsErrorIndex = 0;
  _extendedErrorCapturing = false;
  _lastErrorTextLength = 0;
  _lastErrorText[0] = 0;
}

// Look for "\n+CME ERROR: <err>\r\n" or "\n+CMS ERROR: <err>\r\n". Returns true when the <err> has been read.
// (The partial match restarts in the same way as the OK / ERROR matching in sendCommandWithResponse.)
bool DevIridium9604::extendedErrorCheck(char c)
{
  if (_extendedErrorCapturing) // Read the <err> text: up to the end of the line
  {
    if ((c == '\r') || (c == '\n'))
    {
      while ((_lastErrorTextLength > 0) && (_lastErrorText[_lastErrorTextLength - 1] == ' '))
        _lastErrorTextLength--; // Trim any trailing spaces
      _lastErrorText[_lastErrorTextLength] = 0;
      _extendedErrorCapturing = false;
      _cmeErrorIndex = 0;
      _cmsErrorIndex = 0;
      return true;
    }
    if ((_lastErrorTextLength == 0) && (c == ' ')) // Skip the space after the colon
      return false;
    if (_lastErrorTextLength < (_lastErrorTextSize - 1))
      _lastErrorText[_lastErrorTextLength++] = c;
    return false;
  }

  const int cmeLen = (int)sizeof(IRIDIUM_9604_RESPONSE_CME_ERROR) - 1;
  const int cmsLen = (int)sizeof(IRIDIUM_9604_RESPONSE_CMS_ERROR) - 1;

  if (c == IRIDIUM_9604_RESPONSE_CME_ERROR[_cmeErrorIndex])
    _cmeErrorIndex++;
  else
    _cmeErrorIndex = (c == IRIDIUM_9604_RESPONSE_CME_ERROR[0]) ? 1 : 0;

  if (c == IRIDIUM_9604_RESPONSE_CMS_ERROR[_cmsErrorIndex])
    _cmsErrorIndex++;
  else
    _cmsErrorIndex = (c == IRIDIUM_9604_RESPONSE_CMS_ERROR[0]) ? 1 : 0;

  if ((_cmeErrorIndex == cmeLen) || (_cmsErrorIndex == cmsLen))
  {
    _extendedErrorCapturing = true;
    _lastErrorTextLength = 0;
    _lastErrorText[0] = 0;
  }
  return false;
}

// This prunes the backlog of non-actionable events. Only the events which contain a URC known to one of the
// URC handlers are kept - see urcHandlerVector::isURC()
void DevIridium9604::pruneBacklog()
{
  char *event;

  if ((_iridiumResponseBacklog == nullptr) || (_pruneBuffer == nullptr))
    return;

  memset(_pruneBuffer, 0, _RXBuffSize); // Clear the _pruneBuffer

  _iridiumResponseBacklog[_iridiumResponseBacklogLength] = 0; // Make sure the backlog is NULL-terminated
  _iridiumResponseBacklogLength = 0; // Zero the backlog length

  char *preservedEvent;
  event = strtok_r(_iridiumResponseBacklog, "\r\n", &preservedEvent); // Look for an 'event' - something ending in \r\n

  while (event != nullptr) // If event is actionable, add it to pruneBuffer.
  {
    // These are the events we want to keep so they can be processed by poll / bufferedPoll
    if (urcHandlers.isURC(event))
    {
      size_t eventLen = strlen(event);
      if ((_iridiumResponseBacklogLength + eventLen + 2) < (_RXBuffSize - 1)) // Don't overflow the buffer
      {
        strcat(_pruneBuffer, event);  // The URCs are all readable text so using strcat is OK
        strcat(_pruneBuffer, "\r\n"); // strtok blows away delimiter, but we want that for later.
        _iridiumResponseBacklogLength += eventLen + 2; // Add the length of this event to _iridiumResponseBacklogLength
      }
    }

    event = strtok_r(nullptr, "\r\n", &preservedEvent); // Walk though any remaining events
  }

  memset(_iridiumResponseBacklog, 0, _RXBuffSize);                                       // Clear out backlog buffer.
  memcpy(_iridiumResponseBacklog, _pruneBuffer, _iridiumResponseBacklogLength); // Copy the pruned buffer back into the backlog
}
