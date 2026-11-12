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
 * @file Iridium_9604_Satellite.cpp
 *
 * Iridium satellite (SBD) support - new for the Iridium 9604.
 *
 * Implements all of the AT commands described in section 26 "Satellite" of the Iridium 9604 AT commands
 * manual (IRIDIUM-9604_AT_confidential_v1.5_28Jan2026-BETA): +USATSN, +USATINFO, +CIER, +CULK, +SBDAREG,
 * +SBDD, +SBDDET, +SBDDSC, +SBDI, +SBDIX[A], +SBDLOE, +SBDR, +SBDST, +SBDSX and +SBDW. Plus +SBDREG and
 * +RFSCAN from the "Additional Commands Beta" document.
 *
 * The high-level send / receive methods (sendSBDText, sendReceiveSBDBinary, etc.) follow the API of the
 * SparkFun IridiumSBD library for the Iridium 9602 / 9603 - but note that the 9604 uses HEX-encoded data
 * with +SBDW and +SBDR, and reports the SBD error codes as negative numbers.
 *
 * Note: the satellite AT commands are marked [PROVISIONAL] in the manual. The response formats are coded
 * defensively: a "+COMMAND:" prefix is accepted with or without a space after the colon, and the responses
 * which are documented without a prefix (+USATSN, +USATINFO, +SBDD, +SBDDSC) are accepted with or without one.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

// Helper: find the start of the response data. If the tag (e.g. "+SBDIX") is present, return the
// first character after the tag, its optional 'A', the colon and any spaces. If the tag is not present
// and allowNoTag is true, return the first non-whitespace character. Otherwise return nullptr.
static const char *findResponseData(const char *response, const char *tag, bool allowNoTag = false)
{
  if (response == nullptr)
    return nullptr;

  const char *searchPtr = strstr(response, tag);
  if (searchPtr != nullptr)
  {
    searchPtr += strlen(tag);
    while ((*searchPtr == 'A') || (*searchPtr == ':') || (*searchPtr == ' '))
      searchPtr++; // Skip the optional A (+SBDIXA), the colon and any spaces
    return searchPtr;
  }

  if (!allowNoTag)
    return nullptr;

  searchPtr = response;
  while ((*searchPtr == '\r') || (*searchPtr == '\n') || (*searchPtr == ' '))
    searchPtr++;
  if (*searchPtr == 0)
    return nullptr;
  return searchPtr;
}

// Helper: convert one HEX character to its value. Returns -1 if the character is not HEX
static int hexValue(char c)
{
  if ((c >= '0') && (c <= '9'))
    return c - '0';
  if ((c >= 'A') && (c <= 'F'))
    return c - 'A' + 10;
  if ((c >= 'a') && (c <= 'f'))
    return c - 'a' + 10;
  return -1;
}

// ===========================================================================================
// +USATSN - Satellite serial number identification
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::getSatelliteSerialNumber(sfe_string_t *serialNumber, sfe_string_t *sbdIMEI)
{
  IRIDIUM_9604_error_t err;
  char *response;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SAT_SERIAL_NUMBER, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: \r\n<serialNumber>,<sbdImei>\r\n\r\nOK\r\n
  // E.g.: 123AB,901063133440000
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char serial[16] = {0};
    char imei[24] = {0};
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+USATSN", true);
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%15[^,\r\n],%23[0-9]", serial, imei);
    if (scanned == 2)
    {
      if (serialNumber != nullptr)
        *serialNumber = serial;
      if (sbdIMEI != nullptr)
        *sbdIMEI = imei;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

DevIridium9604::sfe_string_t DevIridium9604::getSatelliteIMEI(void)
{
  sfe_string_t serialNumber = "";
  sfe_string_t imei = "";
  if (getSatelliteSerialNumber(&serialNumber, &imei) != IRIDIUM_9604_ERROR_SUCCESS)
    imei = "";
  return imei;
}

DevIridium9604::sfe_string_t DevIridium9604::getSatelliteSerialNumber(void)
{
  sfe_string_t serialNumber = "";
  sfe_string_t imei = "";
  if (getSatelliteSerialNumber(&serialNumber, &imei) != IRIDIUM_9604_ERROR_SUCCESS)
    serialNumber = "";
  return serialNumber;
}

// ===========================================================================================
// +USATINFO - Satellite information
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::getSatelliteInfo(IRIDIUM_9604_sat_info_t *info)
{
  IRIDIUM_9604_error_t err;
  char *response;

  if (info == nullptr)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SAT_INFO, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: \r\n<operator>,<protocol>,<NetworkStackVersion>\r\n\r\nOK\r\n
  // E.g.: 1,SBD,PS25001
  // If URAT is not 10 or data not yet received from modem stack: ERROR
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int op = 0;
    char protocol[8] = {0};
    char version[32] = {0};
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+USATINFO", true);
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d,\"%7[^\",\r\n]\",\"%31[^\"\r\n]", &op, protocol, version); // Quoted?
    if ((searchPtr != nullptr) && (scanned < 2))
      scanned = sscanf(searchPtr, "%d,%7[^,\r\n],%31[^\r\n]", &op, protocol, version); // Unquoted - as documented
    if (scanned >= 2)
    {
      info->op = op;
      memcpy(info->protocol, protocol, sizeof(info->protocol));
      memcpy(info->stackVersion, version, sizeof(info->stackVersion));
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

// ===========================================================================================
// +CIER - Indicator Event Reporting
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::setIndicatorEventReporting(IRIDIUM_9604_cier_mode_t mode, bool signalQuality,
                                                                bool serviceAvailability, bool svBeamCoordinates)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SAT_INDICATOR_EVENTS) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  // +CIER=[<mode>[,<sigind>[,<svcind>[,<antind>[,<sv_beam_coords_ind>]]]]]. <antind> is deprecated and ignored
  sprintf(command, "%s=%d,%d,%d,0,%d", IRIDIUM_9604_SAT_INDICATOR_EVENTS, (int)mode,
          signalQuality ? 1 : 0, serviceAvailability ? 1 : 0, svBeamCoordinates ? 1 : 0);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getIndicatorEventReporting(IRIDIUM_9604_cier_mode_t *mode, bool *signalQuality,
                                                                bool *serviceAvailability, bool *svBeamCoordinates)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SAT_INDICATOR_EVENTS) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_SAT_INDICATOR_EVENTS);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +CIER:<mode>,<sigind>,<svcind>,<antind>,<sv_beam_coords_ind>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int m = 0, sig = 0, svc = 0, ant = 0, sv = 0;
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+CIER");
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d,%d,%d,%d,%d", &m, &sig, &svc, &ant, &sv);
    if (scanned >= 1)
    {
      if (mode != nullptr)
        *mode = (IRIDIUM_9604_cier_mode_t)m;
      if (signalQuality != nullptr)
        *signalQuality = (scanned >= 2) && (sig != 0);
      if (serviceAvailability != nullptr)
        *serviceAvailability = (scanned >= 3) && (svc != 0);
      if (svBeamCoordinates != nullptr)
        *svBeamCoordinates = (scanned >= 5) && (sv != 0);
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

int DevIridium9604::waitForSatelliteSignalQuality(unsigned long timeout)
{
  if (_satelliteSignalQuality >= 0) // Do we already know the signal quality?
    return _satelliteSignalQuality;

  // Make sure the signal quality and service availability URCs are enabled
  IRIDIUM_9604_cier_mode_t mode = IRIDIUM_9604_CIER_MODE_DISABLE;
  bool sig = false, svc = false, sv = false;
  if ((getIndicatorEventReporting(&mode, &sig, &svc, &sv) != IRIDIUM_9604_ERROR_SUCCESS) ||
      (mode != IRIDIUM_9604_CIER_MODE_ENABLE) || (!sig))
  {
    setIndicatorEventReporting(IRIDIUM_9604_CIER_MODE_ENABLE, true, true, sv);
  }

  unsigned long startTime = sfe_millis();
  while ((_satelliteSignalQuality < 0) && ((sfe_millis() - startTime) < timeout))
  {
    bufferedPoll(); // Process the +CIEV URCs
    sfe_delay(10);
  }

  return _satelliteSignalQuality;
}

void DevIridium9604::setSatelliteSignalQualityCallback(void (*signalQualityCallback)(int signalQuality))
{
  setURCCallback(IRIDIUM_9604_SAT_INDICATOR_EVENT_URC, (urcCallback_t)signalQualityCallback, 0);
}

void DevIridium9604::setSatelliteServiceAvailabilityCallback(void (*serviceAvailabilityCallback)(bool serviceAvailable))
{
  setURCCallback(IRIDIUM_9604_SAT_INDICATOR_EVENT_URC, (urcCallback_t)serviceAvailabilityCallback, 1);
}

void DevIridium9604::setSatelliteSVBeamCallback(void (*svBeamCallback)(IRIDIUM_9604_sv_beam_coords_t coords))
{
  setURCCallback(IRIDIUM_9604_SAT_INDICATOR_EVENT_URC, (urcCallback_t)svBeamCallback, 2);
}

// ===========================================================================================
// +CULK - Unlock
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::unlock(const char *unlockKey, IRIDIUM_9604_lock_status_t *status)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if ((unlockKey == nullptr) || (strlen(unlockKey) != 16))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  for (int i = 0; i < 16; i++)
  {
    if (hexValue(unlockKey[i]) < 0)
      return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SAT_UNLOCK) + 20);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%s", IRIDIUM_9604_SAT_UNLOCK, unlockKey);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: +CULK:<status>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int s = -1;
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+CULK");
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d", &s);
    if (scanned == 1)
    {
      if (status != nullptr)
        *status = (IRIDIUM_9604_lock_status_t)s;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_lock_status_t DevIridium9604::getLockStatus(void)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  IRIDIUM_9604_lock_status_t status = IRIDIUM_9604_LOCK_STATUS_INVALID;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SAT_UNLOCK) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_LOCK_STATUS_INVALID;
  sprintf(command, "%s?", IRIDIUM_9604_SAT_UNLOCK);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_LOCK_STATUS_INVALID;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +CULK:<status>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int s = -1;
    const char *searchPtr = findResponseData(response, "+CULK");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &s) == 1))
      status = (IRIDIUM_9604_lock_status_t)s;
  }

  free(command);
  free(response);
  return status;
}

// ===========================================================================================
// +SBDAREG - Automatic Registration
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::setSBDAutoRegistration(IRIDIUM_9604_sbdareg_mode_t mode)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_AUTO_REGISTRATION) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_SBD_AUTO_REGISTRATION, (int)mode);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getSBDAutoRegistration(IRIDIUM_9604_sbdareg_mode_t *mode)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_AUTO_REGISTRATION) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_SBD_AUTO_REGISTRATION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +SBDAREG:<mode>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int m = 0;
    const char *searchPtr = findResponseData(response, "+SBDAREG");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &m) == 1))
    {
      if (mode != nullptr)
        *mode = (IRIDIUM_9604_sbdareg_mode_t)m;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

void DevIridium9604::setSBDAutoRegistrationCallback(void (*autoRegistrationCallback)(IRIDIUM_9604_areg_event_t event, int regError))
{
  setURCCallback(IRIDIUM_9604_SBD_AUTO_REGISTRATION_URC, (urcCallback_t)autoRegistrationCallback);
}

// ===========================================================================================
// +SBDD - Clear SBD Message Buffer(s)
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::clearSBDBuffers(IRIDIUM_9604_sbd_clear_t buffers)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  // The 9604 needs an equals: AT+SBDD=<Delete type>. AT+SBDD<Delete type> (the 9602 / 9603 format, and
  // the format shown in the 9604 AT manual v1.5 BETA) returns "+CME ERROR: unknown"
  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_CLEAR_BUFFERS) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_SBD_CLEAR_BUFFERS, (int)buffers); // E.g. AT+SBDD=0

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: \r\n+SBDD:<result>\r\n\r\nOK\r\n (the manual shows <result> without the +SBDD: prefix - also accepted)
  // <result>: 0 = buffer(s) cleared successfully; 1 = an error occurred
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int result = 0;
    const char *searchPtr = findResponseData(response, "+SBDD:", true); // The colon avoids matching an echoed AT+SBDD=
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &result) == 1))
    {
      if (result != 0)
        err = IRIDIUM_9604_ERROR_ERROR;
    }
    // If the response is just OK, assume success
  }

  free(command);
  free(response);
  return err;
}

// ===========================================================================================
// +SBDDET - Detach
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::sbdDetach(int *error)
{
  IRIDIUM_9604_error_t err;
  char *response;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SBD_DETACH, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, _sbdATTimeout);

  // Response format: +SBDDET:<status>,<error>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int status = 1, e = 0;
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+SBDDET");
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d,%d", &status, &e);
    if (scanned >= 1)
    {
      if (error != nullptr)
        *error = (scanned == 2) ? e : 0;
      if (status != 0)
        err = IRIDIUM_9604_ERROR_SBD_SESSION_FAILED;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

// ===========================================================================================
// +SBDDSC - Delivery Short Code
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::setSBDDeliveryShortCode(uint8_t dsc)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_DELIVERY_SHORT_CODE) + 6);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%u", IRIDIUM_9604_SBD_DELIVERY_SHORT_CODE, (unsigned int)dsc); // All values must be entered in decimal

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response: the DSC return code: 0 = OK; 1 = DSC_ERROR_CODE
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int result = 0;
    const char *searchPtr = findResponseData(response, "+SBDDSC", true);
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &result) == 1))
    {
      if (result != 0)
        err = IRIDIUM_9604_ERROR_ERROR;
    }
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getSBDDeliveryShortCode(uint8_t *dsc)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_DELIVERY_SHORT_CODE) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_SBD_DELIVERY_SHORT_CODE);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +SBDDSC:<dsc>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    unsigned int d = 0;
    const char *searchPtr = findResponseData(response, "+SBDDSC");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%u", &d) == 1))
    {
      if (dsc != nullptr)
        *dsc = (uint8_t)d;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

// ===========================================================================================
// +SBDI / +SBDIX / +SBDIXA - Initiate an SBD Session
// ===========================================================================================

// Helper: parse the six +SBDIX / +SBDI fields. data points to the first character after the colon
static bool parseSBDSession(const char *data, IRIDIUM_9604_sbd_session_t &session)
{
  if (data == nullptr)
    return false;
  return (sscanf(data, "%d,%d,%d,%d,%d,%d", &session.moStatus, &session.moMSN, &session.mtStatus,
                 &session.mtMSN, &session.mtLength, &session.mtQueued) == 6);
}

IRIDIUM_9604_error_t DevIridium9604::sbdSessionInternal(const char *command, const char *responseTag, IRIDIUM_9604_sbd_session_t *result)
{
  IRIDIUM_9604_error_t err;
  char *response;

  bool highLevel = _sbdHighLevelNext; // Was the session started by sendReceiveSBD?
  _sbdHighLevelNext = false;

  if (_sbdState != IRIDIUM_9604_SBD_STATE_IDLE) // Is a non-blocking session already in progress?
    return IRIDIUM_9604_ERROR_SBD_BUSY;

  // Non-blocking: send the command and return. bufferedPoll watches for the result and calls the callback
  if (_sbdCallback != nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("sbdSession: starting a non-blocking SBD session. Call bufferedPoll to check for the result. Timeout (ms): ");
      debugPrintln(_sbdATTimeout);
    }

    extendedErrorReset();
    sendCommand(command, true); // This copies any data which has already arrived into the backlog first
    pruneBacklog(); // Remove any old non-URC lines (e.g. a stray ERROR) from the backlog - so they can not be mistaken for the session result

    _sbdExtended = (strcmp(responseTag, "+SBDI:") != 0);
    _sbdHighLevel = highLevel;
    _sbdComplete = false;
    _sbdHaveResult = false;
    _sbdStartTime = sfe_millis();
    _sbdState = IRIDIUM_9604_SBD_STATE_IN_PROGRESS;
    return IRIDIUM_9604_ERROR_SUCCESS;
  }

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  if (_printDebug == true)
  {
    debugPrint("sbdSession: starting an SBD session. This can take several minutes. AT timeout (ms): ");
    debugPrintln(_sbdATTimeout);
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, _sbdATTimeout);

  // Response format: +SBDIX:<MO status>,<MOMSN>,<MT status>,<MTMSN>,<MT length>,<MT queued>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    IRIDIUM_9604_sbd_session_t session;
    if (parseSBDSession(findResponseData(response, responseTag), session))
    {
      _lastSBDSession = session;
      if (result != nullptr)
        *result = session;
      printSBDSession(session);
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  _lastSBDSessionStatus = err;

  free(response);
  return err;
}

void DevIridium9604::printSBDSession(const IRIDIUM_9604_sbd_session_t &session)
{
  if (_printDebug == true)
  {
    debugPrint("sbdSession: MO status: ");
    debugPrint(session.moStatus);
    debugPrint(" (");
    debugPrint(getSBDErrorString(session.moStatus));
    debugPrint(") MOMSN: ");
    debugPrint(session.moMSN);
    debugPrint(" MT status: ");
    debugPrint(session.mtStatus);
    debugPrint(" MTMSN: ");
    debugPrint(session.mtMSN);
    debugPrint(" MT length: ");
    debugPrint(session.mtLength);
    debugPrint(" MT queued: ");
    debugPrintln(session.mtQueued);
  }
}

// ===========================================================================================
// Non-blocking SBD sessions - see setSBDCallback
// ===========================================================================================

// Called by bufferedPoll for each event (line) while a non-blocking session is in progress
bool DevIridium9604::processSBDSessionEvent(const char *event)
{
  if ((_sbdState == IRIDIUM_9604_SBD_STATE_IDLE) || (_sbdComplete) || (event == nullptr))
    return false;

  bool cancelling = (_sbdState == IRIDIUM_9604_SBD_STATE_CANCELLING);

  // The session result: +SBDIX:<MO status>,<MOMSN>,<MT status>,<MTMSN>,<MT length>,<MT queued>
  // (The colon avoids matching an echoed AT+SBDIX)
  const char *tag = nullptr;
  if (_sbdExtended)
  {
    tag = strstr(event, "+SBDIX:");
    if (tag == nullptr)
      tag = strstr(event, "+SBDIXA:");
  }
  else
    tag = strstr(event, "+SBDI:");

  if (tag != nullptr)
  {
    IRIDIUM_9604_sbd_session_t session;
    const char *data = strchr(tag, ':') + 1;
    while (*data == ' ')
      data++;
    if (parseSBDSession(data, session))
    {
      _lastSBDSession = session;
      _sbdHaveResult = true;
      printSBDSession(session);
      IRIDIUM_9604_error_t status = _sbdHighLevel ? checkSBDSessionResult(session) : IRIDIUM_9604_ERROR_SUCCESS;
      completeSBDSession(cancelling ? IRIDIUM_9604_ERROR_SBD_CANCELLED : status);
    }
    else
      completeSBDSession(cancelling ? IRIDIUM_9604_ERROR_SBD_CANCELLED : IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE);
    return true;
  }

  // The session failed to start: ERROR or +CME ERROR: <err>
  if (strcmp(event, "ERROR") == 0)
  {
    completeSBDSession(cancelling ? IRIDIUM_9604_ERROR_SBD_CANCELLED : IRIDIUM_9604_ERROR_ERROR);
    return true;
  }
  if ((strncmp(event, "+CME ERROR:", 11) == 0) || (strncmp(event, "+CMS ERROR:", 11) == 0))
  {
    const char *err = event + 11;
    while (*err == ' ')
      err++;
    strncpy(_lastErrorText, err, _lastErrorTextSize - 1);
    _lastErrorText[_lastErrorTextSize - 1] = 0;
    _lastErrorTextLength = strlen(_lastErrorText);
    if (_printDebug == true)
    {
      debugPrint("sbdSession: error: ");
      debugPrintln(_lastErrorText);
    }
    completeSBDSession(cancelling ? IRIDIUM_9604_ERROR_SBD_CANCELLED : IRIDIUM_9604_ERROR_ERROR);
    return true;
  }

  // Cancelling: the session was aborted (the final result code is ABORTED - or OK)
  if (cancelling && ((strcmp(event, "ABORTED") == 0) || (strcmp(event, "OK") == 0)))
  {
    completeSBDSession(IRIDIUM_9604_ERROR_SBD_CANCELLED);
    return true;
  }

  return false;
}

void DevIridium9604::completeSBDSession(IRIDIUM_9604_error_t status)
{
  _sbdCompleteStatus = status;
  _sbdComplete = true;
}

// Called by bufferedPoll - after the events have been processed - so the callback can call other library methods
void DevIridium9604::checkSBDSession(void)
{
  if (_sbdState == IRIDIUM_9604_SBD_STATE_IDLE)
    return;

  if (!_sbdComplete)
  {
    if ((_sbdState == IRIDIUM_9604_SBD_STATE_IN_PROGRESS) && ((sfe_millis() - _sbdStartTime) >= _sbdATTimeout))
    {
      if (_printDebug == true)
        debugPrintln("checkSBDSession: the SBD session timed out");
      completeSBDSession(IRIDIUM_9604_ERROR_TIMEOUT);
    }
    else if ((_sbdState == IRIDIUM_9604_SBD_STATE_CANCELLING) && ((sfe_millis() - _sbdStartTime) >= IRIDIUM_9604_SBD_CANCEL_TIMEOUT))
    {
      if (_printDebug == true)
        debugPrintln("checkSBDSession: no final result code after the cancel. Giving up");
      completeSBDSession(IRIDIUM_9604_ERROR_SBD_CANCELLED);
    }
    else
      return; // Still in progress
  }

  // The session is complete. The module can accept AT commands again
  IRIDIUM_9604_error_t status = _sbdCompleteStatus;
  _sbdState = IRIDIUM_9604_SBD_STATE_IDLE;
  _sbdComplete = false;

  // sendReceiveSBD: read the MT message (if one was received)
  if ((_sbdHighLevel) && (status == IRIDIUM_9604_ERROR_SUCCESS) && (_sbdHaveResult) && (_lastSBDSession.mtStatus == 1) &&
      (_lastSBDSession.mtLength > 0) && (_sbdRxBuffer != nullptr) && (_sbdRxLength != nullptr))
  {
    size_t bytesRead = 0;
    status = readSBDData(_sbdRxBuffer, _sbdRxBufferSize, &bytesRead);
    *_sbdRxLength = bytesRead;
  }
  _sbdHighLevel = false;
  _sbdRxBuffer = nullptr;
  _sbdRxLength = nullptr;
  _sbdRxBufferSize = 0;

  _lastSBDSessionStatus = status;

  if (_printDebug == true)
  {
    debugPrint("checkSBDSession: the SBD session is complete. Status: ");
    debugPrintln((int)status);
  }

  if (_sbdCallback != nullptr)
  {
    IRIDIUM_9604_sbd_session_t session = _lastSBDSession; // Copy it - the callback might start another session
    _sbdCallback(status, _sbdHaveResult ? &session : nullptr);
  }
}

IRIDIUM_9604_error_t DevIridium9604::cancelSBDSession(void)
{
  if (_sbdState == IRIDIUM_9604_SBD_STATE_CANCELLING)
    return IRIDIUM_9604_ERROR_SUCCESS; // Already cancelling

  if ((_sbdState != IRIDIUM_9604_SBD_STATE_IN_PROGRESS) || (_sbdComplete)) // No session - or it is already complete (the callback will be called)
    return IRIDIUM_9604_ERROR_INVALID;

  if (_printDebug == true)
    debugPrintln("cancelSBDSession: sending CR to abort the SBD session");

  hwWrite('\r'); // A character sent during an abortable command aborts it
  _sbdState = IRIDIUM_9604_SBD_STATE_CANCELLING;
  _sbdStartTime = sfe_millis();
  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::sbdSession(IRIDIUM_9604_sbd_session_t *result)
{
  return sbdSessionInternal(IRIDIUM_9604_SBD_SESSION, "+SBDI:", result);
}

IRIDIUM_9604_error_t DevIridium9604::sbdSessionExtended(IRIDIUM_9604_sbd_session_t *result, bool answeringRingAlert, const char *location)
{
  IRIDIUM_9604_error_t err;
  char *command;

  size_t commandLen = strlen(IRIDIUM_9604_SBD_SESSION_EXTENDED) + 4;
  if (location != nullptr)
    commandLen += strlen(location);

  command = iridium_calloc_char(commandLen);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  if (location != nullptr)
    sprintf(command, "%s%s=%s", IRIDIUM_9604_SBD_SESSION_EXTENDED, answeringRingAlert ? "A" : "", location);
  else
    sprintf(command, "%s%s", IRIDIUM_9604_SBD_SESSION_EXTENDED, answeringRingAlert ? "A" : "");

  err = sbdSessionInternal(command, "+SBDIX", result); // findResponseData skips the optional 'A' of +SBDIXA:

  free(command);
  return err;
}

// ===========================================================================================
// +SBDLOE - Traffic Management Status
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::getSBDTrafficManagementStatus(int *status, unsigned long *time)
{
  IRIDIUM_9604_error_t err;
  char *response;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // The command may wait up to 10 seconds to acquire the Iridium system time
  err = sendCommandWithResponse(IRIDIUM_9604_SBD_TRAFFIC_MANAGEMENT, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_SBDLOE_TIMEOUT);

  // Response format: +SBDLOE:<status>,<time>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int s = 1;
    unsigned long t = 0;
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+SBDLOE");
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d,%lu", &s, &t);
    if (scanned == 2)
    {
      if (status != nullptr)
        *status = s;
      if (time != nullptr)
        *time = t;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

// ===========================================================================================
// +SBDR - Read Data
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::readSBDData(uint8_t *data, size_t maxLength, size_t *length)
{
  IRIDIUM_9604_error_t err;
  char *response;
  // +SBDR:<length>,"<data>" : the data is HEX encoded - two characters per byte
  const int responseSize = (IRIDIUM_9604_SBD_MAX_MT_LENGTH * 2) + minimumResponseAllocation;

  if (length != nullptr)
    *length = 0;

  response = iridium_calloc_char(responseSize);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SBD_READ_DATA, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT, responseSize - 1);

  // Response format: +SBDR:12,"48656C6C6F20576F726C6421"
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int msgLength = 0;
    const char *searchPtr = findResponseData(response, "+SBDR");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &msgLength) == 1))
    {
      // Find the start of the HEX data: the first quote after the comma. Be tolerant of no quotes
      const char *dataPtr = strchr(searchPtr, ',');
      if (dataPtr != nullptr)
      {
        dataPtr++;
        while ((*dataPtr == ' ') || (*dataPtr == '\"') || (*dataPtr == '\r') || (*dataPtr == '\n'))
          dataPtr++;
      }

      size_t bytesRead = 0;
      bool overflow = false;
      if (dataPtr != nullptr)
      {
        while ((int)bytesRead < msgLength)
        {
          int hi = hexValue(dataPtr[0]);
          int lo = (hi >= 0) ? hexValue(dataPtr[1]) : -1;
          if ((hi < 0) || (lo < 0))
            break; // End of the HEX data (or invalid data)
          if (bytesRead < maxLength)
          {
            if (data != nullptr)
              data[bytesRead] = (uint8_t)((hi << 4) | lo);
          }
          else
            overflow = true;
          bytesRead++;
          dataPtr += 2;
        }
      }

      if ((int)bytesRead != msgLength)
      {
        if (_printDebug == true)
        {
          debugPrint("readSBDData: length mismatch! Expected ");
          debugPrint(msgLength);
          debugPrint(" got ");
          debugPrintln(bytesRead);
        }
      }

      if (length != nullptr)
        *length = (bytesRead > maxLength) ? maxLength : bytesRead;
      if (overflow)
        err = IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::readSBDText(char *text, size_t maxLength)
{
  if ((text == nullptr) || (maxLength == 0))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  size_t length = 0;
  IRIDIUM_9604_error_t err = readSBDData((uint8_t *)text, maxLength - 1, &length); // Leave room for the NULL
  text[length] = 0;
  return err;
}

// ===========================================================================================
// +SBDST - Session Timeout
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::setSBDSessionTimeout(int timeout)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (timeout < 0)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_SESSION_TIMEOUT) + 12);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_SBD_SESSION_TIMEOUT, timeout);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getSBDSessionTimeout(int *timeout)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_SESSION_TIMEOUT) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_SBD_SESSION_TIMEOUT);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +SBDST:<timeout>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int t = 0;
    const char *searchPtr = findResponseData(response, "+SBDST");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &t) == 1))
    {
      if (timeout != nullptr)
        *timeout = t;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

// ===========================================================================================
// +SBDSX - Status Extended
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::getSBDStatusExtended(IRIDIUM_9604_sbd_status_t *status)
{
  IRIDIUM_9604_error_t err;
  char *response;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SBD_STATUS_EXTENDED, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +SBDSX: <MO flag>, <MOMSN>, <MT flag>, <MTMSN>, <RA flag>, <msg waiting>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    IRIDIUM_9604_sbd_status_t s;
    int scanned = 0;
    const char *searchPtr = findResponseData(response, "+SBDSX");
    if (searchPtr != nullptr)
      scanned = sscanf(searchPtr, "%d , %d , %d , %d , %d , %d", &s.moFlag, &s.moMSN, &s.mtFlag, &s.mtMSN, &s.raFlag, &s.msgWaiting);
    if (scanned == 6)
    {
      if (status != nullptr)
        *status = s;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

bool DevIridium9604::hasRingAlert(void)
{
  IRIDIUM_9604_sbd_status_t status;
  if (getSBDStatusExtended(&status) != IRIDIUM_9604_ERROR_SUCCESS)
    return false;
  return (status.raFlag == 1);
}

// ===========================================================================================
// +SBDW - Write Data
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::writeSBDData(const uint8_t *data, size_t length, int *status)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  static const char hexDigits[] = "0123456789ABCDEF";

  if (status != nullptr)
    *status = -1;

  if ((data == nullptr) && (length > 0))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  if (length > IRIDIUM_9604_SBD_MAX_MO_LENGTH)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  // +SBDW=<length>,"<data>" : the data is HEX encoded - two characters per byte
  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_WRITE_DATA) + 12 + (length * 2));
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  int pos = sprintf(command, "%s=%u,\"", IRIDIUM_9604_SBD_WRITE_DATA, (unsigned int)length);
  for (size_t i = 0; i < length; i++)
  {
    command[pos++] = hexDigits[data[i] >> 4];
    command[pos++] = hexDigits[data[i] & 0x0F];
  }
  command[pos++] = '\"';
  command[pos] = 0;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: +SBDW:<status>[,<length>]
  // <status>: 0 = success; 1 = length mismatch; 2 = invalid characters; 3 = length out of range
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int s = -1;
    const char *searchPtr = findResponseData(response, "+SBDW");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &s) == 1))
    {
      if (status != nullptr)
        *status = s;
      if (s != 0)
      {
        if (_printDebug == true)
        {
          debugPrint("writeSBDData: +SBDW status: ");
          debugPrintln(s);
        }
        err = IRIDIUM_9604_ERROR_SBD_WRITE_FAILED;
      }
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::writeSBDText(const char *text, int *status)
{
  if (text == nullptr)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  return writeSBDData((const uint8_t *)text, strlen(text), status);
}

// ===========================================================================================
// +SBDREG - Query Network Registration (Additional Commands Beta)
// ===========================================================================================

IRIDIUM_9604_sbdreg_status_t DevIridium9604::getSBDRegistrationStatus(void)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  IRIDIUM_9604_sbdreg_status_t status = IRIDIUM_9604_SBDREG_INVALID;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SBD_REGISTRATION) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_SBDREG_INVALID;
  sprintf(command, "%s?", IRIDIUM_9604_SBD_REGISTRATION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_SBDREG_INVALID;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: +SBDREG:<status>
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int s = -1;
    const char *searchPtr = findResponseData(response, "+SBDREG");
    if ((searchPtr != nullptr) && (sscanf(searchPtr, "%d", &s) == 1))
      status = (IRIDIUM_9604_sbdreg_status_t)s;
  }

  free(command);
  free(response);
  return status;
}

// ===========================================================================================
// +RFSCAN - Satellite RF Scan (Additional Commands Beta)
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::satelliteRFScan(int16_t *results, int *numResults, unsigned long timeout)
{
  IRIDIUM_9604_error_t err;
  char *response;
  // 252 values of up to 6 characters, plus ", " separators
  const int responseSize = (IRIDIUM_9604_RFSCAN_NUM_CHANNELS * 8) + minimumResponseAllocation;

  if (numResults != nullptr)
    *numResults = 0;

  response = iridium_calloc_char(responseSize);
  if (response == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  err = sendCommandWithResponse(IRIDIUM_9604_SAT_RF_SCAN, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, timeout, responseSize - 1);

  // Response format: +RFSCAN:"[-1248, -1245, -1218, ... -1229, -1237]"
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    const char *searchPtr = findResponseData(response, "+RFSCAN");
    if (searchPtr != nullptr)
      searchPtr = strchr(searchPtr, '[');
    if (searchPtr != nullptr)
    {
      searchPtr++; // Skip the [
      int count = 0;
      while ((count < IRIDIUM_9604_RFSCAN_NUM_CHANNELS) && (*searchPtr != ']') && (*searchPtr != 0))
      {
        char *endPtr;
        long value = strtol(searchPtr, &endPtr, 10);
        if (endPtr == searchPtr) // No number found
          break;
        if (results != nullptr)
          results[count] = (int16_t)value;
        count++;
        searchPtr = endPtr;
        while ((*searchPtr == ',') || (*searchPtr == ' ') || (*searchPtr == '\r') || (*searchPtr == '\n'))
          searchPtr++;
      }
      if (numResults != nullptr)
        *numResults = count;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

// ===========================================================================================
// SBD error codes
// ===========================================================================================

const char *DevIridium9604::getSBDErrorString(int error)
{
  if (error < 0)
    error = 0 - error; // The 9604 reports the +SBDIX <MO status> and +SBDDET <error> as negative numbers

  switch (error)
  {
  // Gateway-reported values
  case 0:
    return "Success";
  case 1:
    return "Success, but the MT message in the queue was too big to be transferred";
  case 2:
    return "Success, but the requested Location Update was not accepted";
  case 3:
  case 4:
    return "Reserved, but indicate success";
  case 5:
  case 6:
  case 7:
  case 8:
    return "Reserved, but indicate failure";
  case 10:
    return "Gateway reported that the call did not complete in the allowed time";
  case 11:
    return "MO message queue at the Gateway is full";
  case 12:
    return "MO message has too many segments";
  case 13:
    return "Gateway reported that the session did not complete";
  case 14:
    return "Invalid segment size";
  case 15:
    return "Access is denied";
  // ISU-reported values
  case 16:
    return "ISU has been locked and may not make SBD calls (see +CULK)";
  case 17:
    return "Gateway not responding (local session timeout)";
  case 18:
    return "Connection lost (RF drop)";
  case 19:
    return "Link failure (a protocol error caused termination of the call)";
  case 32:
    return "No network service, unable to initiate call";
  case 33:
    return "Antenna fault, unable to initiate call";
  case 34:
    return "Radio is disabled, unable to initiate call";
  case 35:
    return "ISU is busy, unable to initiate call";
  case 36:
    return "Try later, must wait 3 minutes since last registration";
  case 37:
    return "SBD service is temporarily disabled";
  case 38:
    return "Try later, traffic management period (see +SBDLOE)";
  case 64:
    return "Band violation (attempt to transmit outside permitted frequency band)";
  case 65:
    return "PLL lock failure; hardware error during attempted transmit";
  default:
    if ((error >= 20) && (error <= 31))
      return "Reserved, but indicate failure";
    if ((error >= 39) && (error <= 63))
      return "Reserved, but indicate failure";
    return "Unknown error";
  }
}

// ===========================================================================================
// High-level SBD send / receive - similar to the SparkFun IridiumSBD library
// ===========================================================================================

IRIDIUM_9604_error_t DevIridium9604::checkSBDSessionResult(const IRIDIUM_9604_sbd_session_t &session)
{
  // Check the MO status. +SBDIX: 0 to -4 = success. (The 9602 / 9603 reported 0 to 4 - and the 9604 has been seen to
  // report 18 for -18 - so use abs to be safe)
  int moStatus = (session.moStatus < 0) ? (0 - session.moStatus) : session.moStatus;
  if (moStatus > 4)
  {
    if (_printDebug == true)
    {
      debugPrint("sendReceiveSBD: SBD session failed: ");
      debugPrintln(getSBDErrorString(session.moStatus));
    }
    return IRIDIUM_9604_ERROR_SBD_SESSION_FAILED;
  }

  // Check the MT status: 0 = no message; 1 = message received; 2 = error
  if (session.mtStatus == 2)
  {
    if (_printDebug == true)
      debugPrintln("sendReceiveSBD: an error occurred while attempting to perform a mailbox check or receive a message");
    return IRIDIUM_9604_ERROR_SBD_SESSION_FAILED;
  }

  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::sendReceiveSBD(const uint8_t *txData, size_t txLength, bool txIsText,
                                                    uint8_t *rxBuffer, size_t *rxLength)
{
  IRIDIUM_9604_error_t err;
  size_t rxBufferSize = (rxLength != nullptr) ? *rxLength : 0;

  if (_sbdState != IRIDIUM_9604_SBD_STATE_IDLE) // Is a non-blocking session already in progress?
    return IRIDIUM_9604_ERROR_SBD_BUSY;

  if (rxLength != nullptr)
    *rxLength = 0;

  (void)txIsText; // Text and binary messages are both written with +SBDW (HEX encoded)

  // Write the MO message - or clear the MO buffer if there is no message to send (receive only)
  if (txData != nullptr)
    err = writeSBDData(txData, txLength);
  else
    err = clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("sendReceiveSBD: write / clear MO buffer failed: ");
      debugPrintln(err);
    }
    _lastSBDSessionStatus = err;
    return err;
  }

  // Non-blocking: start the session and return. checkSBDSession (called by bufferedPoll) checks the result,
  // reads the MT message into rxBuffer and calls the callback
  if (_sbdCallback != nullptr)
  {
    _sbdRxBuffer = rxBuffer;
    _sbdRxLength = rxLength;
    _sbdRxBufferSize = rxBufferSize;
    _sbdHighLevelNext = true;
    err = sbdSessionExtended(nullptr);
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
    {
      _sbdRxBuffer = nullptr;
      _sbdRxLength = nullptr;
      _lastSBDSessionStatus = err;
    }
    return err;
  }

  // Blocking: start the extended SBD session and wait for the result
  IRIDIUM_9604_sbd_session_t session;
  err = sbdSessionExtended(&session);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
    err = checkSBDSessionResult(session);

  if ((err == IRIDIUM_9604_ERROR_SUCCESS) && (session.mtStatus == 1) && (session.mtLength > 0) && (rxBuffer != nullptr) && (rxLength != nullptr))
  {
    size_t bytesRead = 0;
    err = readSBDData(rxBuffer, rxBufferSize, &bytesRead);
    *rxLength = bytesRead;
  }

  _lastSBDSessionStatus = err;
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendSBDText(const char *message)
{
  if (message == nullptr)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  return sendReceiveSBD((const uint8_t *)message, strlen(message), true, nullptr, nullptr);
}

IRIDIUM_9604_error_t DevIridium9604::sendSBDBinary(const uint8_t *txData, size_t txLength)
{
  if (txData == nullptr)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  return sendReceiveSBD(txData, txLength, false, nullptr, nullptr);
}

IRIDIUM_9604_error_t DevIridium9604::sendReceiveSBDText(const char *message, uint8_t *rxBuffer, size_t *rxLength)
{
  return sendReceiveSBD((const uint8_t *)message, (message == nullptr) ? 0 : strlen(message), true, rxBuffer, rxLength);
}

IRIDIUM_9604_error_t DevIridium9604::sendReceiveSBDBinary(const uint8_t *txData, size_t txLength, uint8_t *rxBuffer, size_t *rxLength)
{
  return sendReceiveSBD(txData, txLength, false, rxBuffer, rxLength);
}
