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
 * @file Iridium_9604_GNSS.cpp
 *
 * GNSS: power, position requests, aiding
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"
#include <ctype.h> // isprint, isxdigit

using namespace SparkFun_Iridium_9604;

bool DevIridium9604::isGPSon(void)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  bool on = false;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_POWER) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_GNSS_POWER);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_10_SEC_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    // Example response: "+UGPS: 0" for off "+UGPS: 1,0,1" for on
    // Search for a ':' followed by a '1' or ' 1'
    char *pch1 = strchr(response, ':');
    if (pch1 != nullptr)
    {
      char *pch2 = strchr(response, '1');
      if ((pch2 != nullptr) && ((pch2 == pch1 + 1) || (pch2 == pch1 + 2)))
        on = true;
    }
  }

  free(command);
  free(response);

  return on;
}

IRIDIUM_9604_error_t DevIridium9604::gpsPower(bool enable, gnss_system_t gnss_sys, gnss_aiding_mode_t gnss_aiding)
{
  IRIDIUM_9604_error_t err;
  char *command;
  bool gpsState;

  // Don't turn GPS on/off if it's already on/off
  gpsState = isGPSon();
  if ((enable && gpsState) || (!enable && !gpsState))
  {
    return IRIDIUM_9604_ERROR_SUCCESS;
  }

  // GPS power management
  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_POWER) + 32); // gnss_sys could be up to three digits
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (enable)
  {
    sprintf(command, "%s=1,%d,%d", IRIDIUM_9604_GNSS_POWER, gnss_aiding, gnss_sys);
  }
  else
  {
    sprintf(command, "%s=0", IRIDIUM_9604_GNSS_POWER);
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, 10000);

  free(command);
  return err;
}


IRIDIUM_9604_error_t DevIridium9604::gpsRequest(unsigned int timeout, uint32_t accuracy,
                                    bool detailed, unsigned int sensor)
{
  // AT+ULOC=2,<useCellLocate>,<detailed>,<timeout>,<accuracy>
  IRIDIUM_9604_error_t err;
  char *command;

  // This function will only work if the GPS module is initially turned off.
  if (isGPSon())
  {
    gpsPower(false);
  }

  if (timeout > 999)
    timeout = 999;
  if (accuracy > 999999)
    accuracy = 999999;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_REQUEST_LOCATION) + 24);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=2,%d,%d,%d,%d", IRIDIUM_9604_GNSS_REQUEST_LOCATION,
          sensor, detailed ? 1 : 0, timeout, (int)accuracy);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::gpsAidingServerConf(const char *primaryServer, const char *secondaryServer, const char *authToken,
                                             unsigned int days, unsigned int period, unsigned int resolution,
                                             unsigned int gnssTypes, unsigned int mode, unsigned int dataType)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_AIDING_SERVER_CONFIGURATION) + 600); // Servers up to 254 characters each, plus the token
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // AT+UGSRV=[<mga_primary_server>],[<mga_secondary_server>],<auth_token>,<days>,<period>,<resolution>,<GNSS_types>,<mode>,<datatype>
  // If a server is nullptr or empty, it is omitted: the module keeps the stored value (the factory-programmed servers)
  char primary[260] = "";
  char secondary[260] = "";
  if ((primaryServer != nullptr) && (primaryServer[0] != '\0'))
    snprintf(primary, sizeof(primary), "\"%s\"", primaryServer);
  if ((secondaryServer != nullptr) && (secondaryServer[0] != '\0'))
    snprintf(secondary, sizeof(secondary), "\"%s\"", secondaryServer);

  sprintf(command, "%s=%s,%s,\"%s\",%d,%d,%d,%d,%d,%d", IRIDIUM_9604_AIDING_SERVER_CONFIGURATION,
          primary, secondary, (authToken == nullptr) ? "" : authToken,
          days, period, resolution, gnssTypes, mode, dataType);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

// ===========================================================================================
// GNSS state, aiding and UBX (+UGPS?, +UGAOS, +UGIND, +UGUBX) - new for the Iridium 9604 library
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::gpsGetState(bool *on, int *aiding, int *systems)
{
  if (on == nullptr)
    return IRIDIUM_9604_ERROR_INVALID;

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_POWER) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_GNSS_POWER);

  char *response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                                     IRIDIUM_9604_10_SEC_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    // Response: "+UGPS: 0" (off) or "+UGPS: 1,<aid_mode>,<GNSS_systems>" (on)
    int mode = 0, aid = 0, sys = 0;
    char *searchPtr = strstr(response, "+UGPS:");
    int scanNum = 0;
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UGPS:");
      while (*searchPtr == ' ')
        searchPtr++;
      scanNum = sscanf(searchPtr, "%d,%d,%d", &mode, &aid, &sys);
    }
    if (scanNum < 1)
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    else
    {
      *on = (mode == 1);
      if (aiding != nullptr)
        *aiding = (scanNum >= 2) ? aid : 0;
      if (systems != nullptr)
        *systems = (scanNum >= 3) ? sys : 0;
    }
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::gpsSetAiding(gnss_aiding_mode_t gnss_aiding, gnss_system_t gnss_sys)
{
  bool on = false;
  int aiding = 0, systems = 0;
  IRIDIUM_9604_error_t err = gpsGetState(&on, &aiding, &systems);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
    return err;

  // The module returns an error if the aiding mode and systems are unchanged. So check first.
  // The module may add QZSS L1S (256) itself: ignore it, unless it was requested
  if (((int)gnss_sys & GNSS_SYSTEM_QZSS_L1S) == 0)
    systems &= ~((int)GNSS_SYSTEM_QZSS_L1S);
  if (on && (aiding == (int)gnss_aiding) && (systems == (int)gnss_sys))
    return IRIDIUM_9604_ERROR_SUCCESS;

  // The aiding mode can be changed while the GNSS is on, but the systems can not: if only the systems are
  // changing, the module returns "+CME ERROR: GPS aiding mode already set". So power the GNSS off first
  if (on && (aiding == (int)gnss_aiding))
  {
    err = gpsPower(false);
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
      return err;
  }

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_POWER) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=1,%d,%d", IRIDIUM_9604_GNSS_POWER, (int)gnss_aiding, (int)gnss_sys);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::gpsRequestAiding(IRIDIUM_9604_gnss_aiding_request_t request, unsigned long timeout)
{
  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_AIDING_REQUEST) + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_GNSS_AIDING_REQUEST, (int)request);

  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, timeout);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setGNSSAidingIndication(bool enable)
{
  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_ASSISTED_IND) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_GNSS_ASSISTED_IND, enable ? 1 : 0);

  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                                     IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendUBX(const char *ubxHex, char *responseHex, size_t responseHexSize, unsigned long timeout)
{
  if (ubxHex == nullptr)
    return IRIDIUM_9604_ERROR_INVALID;
  if ((responseHex != nullptr) && (responseHexSize > 0))
    responseHex[0] = '\0';

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_UBX) + strlen(ubxHex) + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_GNSS_UBX, ubxHex);

  // The response can be split over several "+UGUBX:" lines. Allow for the prefixes, quotes and line endings
  size_t rawSize = responseHexSize + 256;
  if (rawSize < (size_t)minimumResponseAllocation)
    rawSize = minimumResponseAllocation;
  char *response = iridium_calloc_char(rawSize);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                                     timeout, (int)rawSize - 1); // Leave room for the NULL

  if ((err == IRIDIUM_9604_ERROR_SUCCESS) && (responseHex != nullptr) && (responseHexSize > 0))
  {
    // Response: +UGUBX: "B56201..." (possibly several lines) or +UGUBX: "no message"
    // Copy the hex digits from each quoted string. Ignore "no message"
    size_t outIndex = 0;
    char *searchPtr = response;
    while ((searchPtr = strstr(searchPtr, "+UGUBX:")) != nullptr)
    {
      searchPtr += strlen("+UGUBX:");
      char *quote = strchr(searchPtr, '\"');
      char *lineEnd = strchr(searchPtr, '\n');
      if ((quote == nullptr) || ((lineEnd != nullptr) && (lineEnd < quote)))
        continue; // No quoted string on this line
      searchPtr = quote + 1;
      // Only use the string if it is all hex digits (and spaces). (Ignore e.g. "no message")
      bool isHex = true;
      for (char *p = searchPtr; (*p != '\"') && (*p != '\0'); p++)
        if (!isxdigit((unsigned char)*p) && (*p != ' '))
          isHex = false;
      while ((*searchPtr != '\"') && (*searchPtr != '\0'))
      {
        char c = *searchPtr++;
        if (isHex && isxdigit((unsigned char)c) && (outIndex < (responseHexSize - 1)))
          responseHex[outIndex++] = c;
      }
    }
    responseHex[outIndex] = '\0';
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendUBXmessage(uint8_t msgClass, uint8_t msgId, const uint8_t *payload, uint16_t payloadLen,
                                                    uint8_t *response, size_t responseSize, size_t *responseLen, unsigned long timeout)
{
  if (responseLen != nullptr)
    *responseLen = 0;
  if ((payloadLen > 0) && (payload == nullptr))
    return IRIDIUM_9604_ERROR_INVALID;

  // Build the message: sync chars, class, ID, length (little-endian), payload, checksum (8-bit Fletcher over class to payload)
  size_t msgLen = (size_t)payloadLen + 8;
  char *ubxHex = iridium_calloc_char((msgLen * 2) + 1);
  if (ubxHex == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  uint8_t ckA = 0, ckB = 0;
  size_t hexIndex = 0;
  for (size_t i = 0; i < msgLen; i++)
  {
    uint8_t b;
    if (i == 0)
      b = 0xB5;
    else if (i == 1)
      b = 0x62;
    else if (i == 2)
      b = msgClass;
    else if (i == 3)
      b = msgId;
    else if (i == 4)
      b = (uint8_t)(payloadLen & 0xFF);
    else if (i == 5)
      b = (uint8_t)(payloadLen >> 8);
    else if (i < msgLen - 2)
      b = payload[i - 6];
    else if (i == msgLen - 2)
      b = ckA;
    else
      b = ckB;
    if ((i >= 2) && (i < msgLen - 2))
    {
      ckA += b;
      ckB += ckA;
    }
    sprintf(&ubxHex[hexIndex], "%02X", b);
    hexIndex += 2;
  }

  size_t responseHexSize = ((response != nullptr) && (responseSize > 0)) ? (responseSize * 2) + 1 : 0;
  char *responseHex = nullptr;
  if (responseHexSize > 0)
  {
    responseHex = iridium_calloc_char(responseHexSize);
    if (responseHex == nullptr)
    {
      free(ubxHex);
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    }
  }

  IRIDIUM_9604_error_t err = sendUBX(ubxHex, responseHex, responseHexSize, timeout);

  if ((err == IRIDIUM_9604_ERROR_SUCCESS) && (responseHex != nullptr))
  {
    // Convert the hex back into bytes
    size_t len = 0;
    for (size_t i = 0; (responseHex[i] != '\0') && (responseHex[i + 1] != '\0') && (len < responseSize); i += 2)
    {
      char pair[3] = {responseHex[i], responseHex[i + 1], '\0'};
      response[len++] = (uint8_t)strtoul(pair, nullptr, 16);
    }
    if (responseLen != nullptr)
      *responseLen = len;
  }

  free(ubxHex);
  if (responseHex != nullptr)
    free(responseHex);
  return err;
}

// ===========================================================================================
// GNSS NMEA (+UGNMEA and the +UUGNMEA URC) - new for the Iridium 9604
// Based on the NMEA message support in the SparkFun u-blox GNSS v4 library
// ===========================================================================================

// Is msgId one of the thirteen NMEA messages supported by AT+UGNMEA?
static bool isSupportedNMEA(const char *msgId)
{
  if (msgId == nullptr)
    return false;
  for (int i = 0; i < IRIDIUM_9604_NUM_NMEA_MESSAGES; i++)
  {
    if (strcmp(msgId, IRIDIUM_9604_NMEA_MESSAGES[i]) == 0)
      return true;
  }
  return false;
}

IRIDIUM_9604_error_t DevIridium9604::setNMEAoutput(const char *msgId, uint8_t rate, uint8_t output)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (!isSupportedNMEA(msgId))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_NMEA) + 24);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // When an NMEA string is disabled (rate 0), the module sets the <output> parameter to 0 automatically
  if (rate == 0)
    sprintf(command, "%s=\"%s\",0", IRIDIUM_9604_GNSS_NMEA, msgId);
  else
    sprintf(command, "%s=\"%s\",%u,%u", IRIDIUM_9604_GNSS_NMEA, msgId, (unsigned int)rate, (unsigned int)output);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    // Record the destination. If a URC is enabled, make sure the message storage is allocated
    // (If the message's header has been commented out of nmeaMessageVector.h, these calls do nothing)
    bool urc = (rate > 0) && ((output & IRIDIUM_9604_NMEA_OUTPUT_URC) != 0);
    bool memory = (rate > 0) && ((output & IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != 0);
    nmeaMessages.setURCEnabled(msgId, urc);
    nmeaMessages.setMemoryEnabled(msgId, memory);
    if (urc || memory)
      nmeaMessages.initStorage(msgId);
    nmeaMessages.setModuleQueried(msgId, false);
  }

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setAllNMEAoutput(uint8_t rate, uint8_t output)
{
  IRIDIUM_9604_error_t result = IRIDIUM_9604_ERROR_SUCCESS;
  for (int i = 0; i < IRIDIUM_9604_NUM_NMEA_MESSAGES; i++)
  {
    IRIDIUM_9604_error_t err = setNMEAoutput(IRIDIUM_9604_NMEA_MESSAGES[i], rate, output);
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
      result = err; // Keep going, but report the failure
  }
  return result;
}

IRIDIUM_9604_error_t DevIridium9604::getNMEAoutput(const char *msgId, uint8_t *rate, uint8_t *output)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if (!isSupportedNMEA(msgId))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_NMEA) + 10);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_GNSS_NMEA, msgId);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: \r\n+UGNMEA: "RMC",4,1\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    int r = 0, o = 0;
    char *searchPtr = strstr(response, "+UGNMEA:");
    if (searchPtr != nullptr)
    {
      searchPtr = strchr(searchPtr, ','); // Skip the tag
      if (searchPtr != nullptr)
        scanned = sscanf(searchPtr, ",%d,%d", &r, &o);
    }
    if (scanned >= 1)
    {
      if (rate != nullptr)
        *rate = (uint8_t)r;
      if (output != nullptr)
        *output = (scanned == 2) ? (uint8_t)o : 0;
      bool urc = (r > 0) && ((o & IRIDIUM_9604_NMEA_OUTPUT_URC) != 0) && (scanned == 2);
      bool memory = (r > 0) && ((o & IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != 0) && (scanned == 2);
      nmeaMessages.setURCEnabled(msgId, urc);
      nmeaMessages.setMemoryEnabled(msgId, memory);
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::pollNMEA(void)
{
  // AT+UGNMEA? outputs every message stored in the module's NMEA buffer, then empties the buffer.
  // The buffer is circular and can hold many messages - far more than will fit in a response buffer.
  // So, process each +UGNMEA line as it arrives. That way there is no limit, and the newest messages are always processed.
  // Response format:
  // +UGNMEA: "$GPGSV,1,1,03,12,,,42,24,,,47,32,,,37,5*66"
  // +UGNMEA: "$GPRMC,083559.00,A,4717.11437,N,00833.91522,E,0.004,77.52,091202,,,A,V*57"
  // OK
  IRIDIUM_9604_error_t err = IRIDIUM_9604_ERROR_NO_RESPONSE;
  char command[16];
  const int lineSize = 128; // An NMEA message is at most 82 characters, plus the +UGNMEA: prefix and quotes
  char *line;
  int lineLen = 0;
  bool passThrough = false; // true if the current line is too long for line: it is not +UGNMEA. Copy it to the backlog
  bool done = false;
  unsigned int charsRead = 0;
  int numProcessed = 0;
  const char prefix[] = "+UGNMEA:";

  if (_sbdState != IRIDIUM_9604_SBD_STATE_IDLE) // A non-blocking SBD session is in progress. The module can not accept commands
    return IRIDIUM_9604_ERROR_SBD_BUSY;

  line = iridium_calloc_char(lineSize);
  if (line == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  snprintf(command, sizeof(command), "%s?", IRIDIUM_9604_GNSS_NMEA);

  if (_printDebug == true)
  {
    debugPrint("pollNMEA: Command: ");
    debugPrintln(command);
  }

  extendedErrorReset();
  sendCommand(command, true);
  unsigned long timeIn = sfe_millis();

  // Time out if nothing arrives for IRIDIUM_9604_10_SEC_TIMEOUT
  while ((!done) && ((sfe_millis() - timeIn) < IRIDIUM_9604_10_SEC_TIMEOUT))
  {
    if (hwAvailable() <= 0) // hwAvailable can return -1 if the serial port is nullptr
    {
      sfe_yield();
      continue;
    }

    char c = readChar();
    charsRead++;
    timeIn = sfe_millis();

    if (extendedErrorCheck(c)) // +CME ERROR: <err>
    {
      err = IRIDIUM_9604_ERROR_ERROR;
      done = true;
      continue;
    }

    if ((c != '\r') && (c != '\n'))
    {
      if (passThrough)
        addToBacklog(c);
      else if (lineLen < (lineSize - 1))
        line[lineLen++] = c;
      else // The line is too long to be +UGNMEA. Copy it to the backlog
      {
        for (int i = 0; i < lineLen; i++)
          addToBacklog(line[i]);
        addToBacklog(c);
        passThrough = true;
      }
      continue;
    }

    // End of line
    if (passThrough)
    {
      addToBacklog('\r');
      addToBacklog('\n');
    }
    else if (lineLen > 0)
    {
      line[lineLen] = 0;
      if (strcmp(line, "OK") == 0)
      {
        err = IRIDIUM_9604_ERROR_SUCCESS;
        done = true;
      }
      else if (strcmp(line, "ERROR") == 0)
      {
        err = IRIDIUM_9604_ERROR_ERROR;
        done = true;
      }
      else if (strncmp(line, prefix, sizeof(prefix) - 1) == 0)
      {
        char *start = strchr(line, '$');
        if (start != nullptr)
        {
          char *end = start;
          while ((*end != '\"') && (*end != 0))
            end++;
          if (processNMEA(start, (size_t)(end - start)))
            numProcessed++;
        }
      }
      else // Something else - e.g. a URC. Keep it in the backlog, for bufferedPoll
      {
        for (int i = 0; i < lineLen; i++)
          addToBacklog(line[i]);
        addToBacklog('\r');
        addToBacklog('\n');
      }
    }
    lineLen = 0;
    passThrough = false;
  }

  free(line);

  pruneBacklog(); // Prune any non-actionable events (e.g. the command echo) from the backlog

  if ((!done) && (charsRead > 0))
    err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;

  if (_printDebug == true)
  {
    debugPrint("pollNMEA: number of NMEA messages processed: ");
    debugPrintln(numProcessed);
    if ((err == IRIDIUM_9604_ERROR_ERROR) && (_lastErrorTextLength > 0))
    {
      debugPrint("pollNMEA: error: ");
      debugPrintln(_lastErrorText);
    }
  }

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
    checkCallbacks(); // Call any callbacks which are waiting

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setClockFromGNSS(void)
{
  // AT+UGTMR (the action command) sets the module clock from the GNSS UTC time
  return sendCommandWithResponse(IRIDIUM_9604_GNSS_TIMER, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);
}

IRIDIUM_9604_error_t DevIridium9604::setGNSSTimeZone(int timeZone)
{
  char command[24];

  if ((timeZone < -96) || (timeZone > 96))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  snprintf(command, sizeof(command), "%s=%d", IRIDIUM_9604_GNSS_TIMER, timeZone);
  return sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);
}

bool DevIridium9604::processNMEA(const char *sentence, size_t length)
{
  if ((sentence == nullptr) || (length < 9)) // Minimum: $xxXXX*hh
    return false;

  if (sentence[0] != '$')
    return false;

  // Find the checksum delimiter
  size_t star = 1;
  while ((star < length) && (sentence[star] != '*'))
    star++;
  if ((star + 2) >= length) // Need the * and two checksum characters
  {
    if (_printDebug == true)
    {
      debugPrint("processNMEA: incomplete NMEA message: ");
      for (size_t i = 0; i < length; i++)
        debugWrite(sentence[i]);
      debugPrintln();
    }
    return false;
  }

  // Check the checksum: the checksum is the exclusive-OR of all characters between the $ and the *
  uint8_t nmeaChecksum = 0;
  for (size_t i = 1; i < star; i++)
    nmeaChecksum ^= (uint8_t)sentence[i];
  char expected[3];
  snprintf(expected, sizeof(expected), "%02X", nmeaChecksum);
  char got1 = sentence[star + 1];
  char got2 = sentence[star + 2];
  if ((got1 >= 'a') && (got1 <= 'f'))
    got1 -= 'a' - 'A';
  if ((got2 >= 'a') && (got2 <= 'f'))
    got2 -= 'a' - 'A';
  if ((got1 != expected[0]) || (got2 != expected[1]))
  {
    debugPrint("processNMEA: NMEA checksum fail! Expected ", true); // Important
    debugPrint(expected, true);
    debugPrint(" Got ", true);
    char checkHex[3] = {sentence[star + 1], sentence[star + 2], 0};
    debugPrintln(checkHex, true);
    return false;
  }

  // The message ID is the three characters after the two character Talker ID: $GNGGA -> GGA
  char msgId[4];
  msgId[0] = sentence[3];
  msgId[1] = sentence[4];
  msgId[2] = sentence[5];
  msgId[3] = 0;

  size_t bytesToCopy = star + 3; // Copy the checksum too
  if (bytesToCopy > length)
    bytesToCopy = length;

  return (nmeaMessages.storePayload(msgId, (const uint8_t *)sentence, (uint16_t)bytesToCopy) == NMEA_STATUS_SUCCESS);
}

bool DevIridium9604::getNMEA(const char *msgId, bool pollIfNoURC)
{
  if (nmeaMessages.initStorage(msgId) != NMEA_STATUS_SUCCESS)
    return false;

  bool queried = false;
  nmeaMessages.moduleQueried(msgId, &queried);
  if (queried) // Fresh data has already arrived - report it, then mark it read ("one-shot")
  {
    nmeaMessages.setModuleQueried(msgId, false);
    return true;
  }

  bool urc = false;
  nmeaMessages.isURCEnabled(msgId, &urc);
  if (urc)
  {
    // The module is outputting this message as a URC. Process any URCs which have arrived
    bufferedPoll();
  }
  else if (pollIfNoURC)
  {
    // Read the module's NMEA memory buffer
    pollNMEA();
  }

  nmeaMessages.moduleQueried(msgId, &queried);
  if (queried) // Fresh data arrived - report it, then mark it read ("one-shot")
    nmeaMessages.setModuleQueried(msgId, false);
  return queried;
}

bool DevIridium9604::getNMEAfield(const char *msgId, const char *field, sfe_string_t &value)
{
  if (nmeaMessages.initStorage(msgId) != NMEA_STATUS_SUCCESS)
    return false;

  return (nmeaMessages.extractValue(msgId, field, value) == NMEA_STATUS_SUCCESS);
}

void DevIridium9604::flushNMEA(const char *msgId)
{
  nmeaMessages.setModuleQueried(msgId, false);
}

// Generic NMEA callback registration - from GNSS v4. Finds the registered message by name and wires up the
// callback; does not itself enable the message (call setNMEAoutput too).
bool DevIridium9604::setNmeaCallbackPtr(const char *msgId, void (*callbackPointerPtr)(nmeaCallbackDataCommon_t *))
{
  nmeaMessage *msg = nmeaMessages.findByName(msgId);
  if (msg == nullptr) // No message registered under that msgId
    return false;

  if (!msg->initStorage()) // Check that RAM has been allocated for the message data
    return false;

  if (!msg->initCallbackStorage()) // Check that RAM has been allocated for the callback copy
    return false;

  return (nmeaMessages.setCallback(msg->_msgId, callbackPointerPtr) == NMEA_STATUS_SUCCESS);
}

// Factory: hands back the opaque per-message object a callback's nmeaCallbackDataCommon_t* points at
DevIridium9604::nmeaMessage *DevIridium9604::getNmeaMessagePtr(nmeaCallbackDataCommon_t *theData)
{
  if (theData == nullptr)
    return nullptr;
  return theData->messagePtr;
}

// Extracts a named field from the message a callback just fired for, reading from its _callbackStorage (the
// copy processNMEA froze when the callback was queued) rather than its live _storage.
// checkCallbacks() sets _callbackReadIndex to the slot this firing is for immediately before calling the callback.
DevIridium9604::sfe_string_t DevIridium9604::getNmeaMessageFieldCallback(nmeaMessage *theMessage, const char *fieldName)
{
  sfe_string_t value = "";
  if ((theMessage != nullptr) && (theMessage->_callbackStorage != nullptr))
  {
    const uint8_t *slot = theMessage->_callbackStorage + ((uint32_t)theMessage->_callbackReadIndex * theMessage->_messageLength);
    theMessage->extractFieldFrom(slot, fieldName, value);
  }
  return value;
}

// Extracts a named field from the message, reading from its live _storage
DevIridium9604::sfe_string_t DevIridium9604::getNmeaMessageField(nmeaMessage *theMessage, const char *fieldName)
{
  sfe_string_t value = "";
  if ((theMessage != nullptr) && (theMessage->_storage != nullptr))
    theMessage->extractFieldFrom(theMessage->_storage, fieldName, value);
  return value;
}

// Variable-length/repeated-block support (NMEA GSV's per-satellite blocks). Reads field 'fieldName' from
// repeated block 'blockIndex' (0..numSV-1) of the callback copy. Returns an empty string if blockIndex is
// out of range.
DevIridium9604::sfe_string_t DevIridium9604::getNmeaMessageBlockFieldCallback(nmeaMessage *theMessage, uint16_t blockIndex, const char *fieldName)
{
  sfe_string_t value = "";
  if ((theMessage != nullptr) && (theMessage->_blockFields != nullptr) && (theMessage->_callbackStorage != nullptr))
  {
    const uint8_t *slot = theMessage->_callbackStorage + ((uint32_t)theMessage->_callbackReadIndex * theMessage->_messageLength);
    theMessage->extractFieldFrom(slot, fieldName, value, theMessage->_blockFields, theMessage->_numBlockFields, blockIndex);
  }
  return value;
}

// As getNmeaMessageBlockFieldCallback, but reads the message's live _storage
DevIridium9604::sfe_string_t DevIridium9604::getNmeaMessageBlockField(nmeaMessage *theMessage, uint16_t blockIndex, const char *fieldName)
{
  sfe_string_t value = "";
  if ((theMessage != nullptr) && (theMessage->_blockFields != nullptr) && (theMessage->_storage != nullptr))
    theMessage->extractFieldFrom(theMessage->_storage, fieldName, value, theMessage->_blockFields, theMessage->_numBlockFields, blockIndex);
  return value;
}
