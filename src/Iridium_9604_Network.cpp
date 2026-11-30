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
 * @file Iridium_9604_Network.cpp
 *
 * Network service (LTE-M): signal quality, registration, operators, APN, SIM, PPP, PDP contexts
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

int8_t DevIridium9604::rssi(void)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int rssi;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SIGNAL_QUALITY) + 1);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s", IRIDIUM_9604_SIGNAL_QUALITY);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, 10000,
                                minimumResponseAllocation, AT_COMMAND);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return -1;
  }

  int scanned = 0;
  char *searchPtr = strstr(response, "+CSQ:");
  if (searchPtr != nullptr)
  {
    searchPtr += strlen("+CSQ:"); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
    scanned = sscanf(searchPtr, "%d,%*d", &rssi);
  }
  if (scanned != 1)
  {
    rssi = -1;
  }

  free(command);
  free(response);
  return rssi;
}

IRIDIUM_9604_error_t DevIridium9604::getExtSignalQuality(signal_quality& signal_quality)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_EXT_SIGNAL_QUALITY) + 1);
  if (command == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s", IRIDIUM_9604_EXT_SIGNAL_QUALITY);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, 10000,
                                minimumResponseAllocation, AT_COMMAND);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return IRIDIUM_9604_ERROR_ERROR;
  }

  int scanned = 0;
  const char * responseStr = "+CESQ:";
  char *searchPtr = strstr(response, responseStr);
  if (searchPtr != nullptr)
  {
    searchPtr += strlen(responseStr); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
    scanned = sscanf(searchPtr, "%u,%u,%u,%u,%u,%u", &signal_quality.rxlev, &signal_quality.ber,
                       &signal_quality.rscp, &signal_quality.enc0, &signal_quality.rsrq, &signal_quality.rsrp);
  }

  err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  if (scanned == 6)
  {
    err = IRIDIUM_9604_ERROR_SUCCESS;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_registration_status_t DevIridium9604::registration(bool eps)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int status;
  const char* tag = eps ? IRIDIUM_9604_EPSREGISTRATION_STATUS : IRIDIUM_9604_REGISTRATION_STATUS;
  command = iridium_calloc_char(strlen(tag) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_REGISTRATION_INVALID;
  sprintf(command, "%s?", tag);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_REGISTRATION_INVALID;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT,
                                minimumResponseAllocation, AT_COMMAND);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return IRIDIUM_9604_REGISTRATION_INVALID;
  }

  int scanned = 0;
  const char *startTag = eps ? IRIDIUM_9604_EPSREGISTRATION_STATUS_URC : IRIDIUM_9604_REGISTRATION_STATUS_URC;
  char *searchPtr = strstr(response, startTag);
  if (searchPtr != nullptr)
  {
    searchPtr += eps ? strlen(IRIDIUM_9604_EPSREGISTRATION_STATUS_URC) : strlen(IRIDIUM_9604_REGISTRATION_STATUS_URC); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
	  scanned = sscanf(searchPtr, "%*d,%d", &status);
  }
  if (scanned != 1)
    status = IRIDIUM_9604_REGISTRATION_INVALID;

  free(command);
  free(response);
  return (IRIDIUM_9604_registration_status_t)status;
}

bool DevIridium9604::setNetworkProfile(mobile_network_operator_t mno, bool autoReset, bool urcNotification)
{
  mobile_network_operator_t currentMno;

  // Check currently set MNO profile
  if (getMNOprofile(&currentMno) != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return false;
  }

  if (currentMno == mno)
  {
    return true;
  }

  // Disable transmit and receive so we can change operator
  if (functionality(MINIMUM_FUNCTIONALITY) != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return false;
  }

  if (setMNOprofile(mno, autoReset, urcNotification) != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return false;
  }

  if (reset() != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return false;
  }

  return true;
}

mobile_network_operator_t DevIridium9604::getNetworkProfile(void)
{
  mobile_network_operator_t mno;
  IRIDIUM_9604_error_t err;

  err = getMNOprofile(&mno);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return MNO_INVALID;
  }
  return mno;
}

IRIDIUM_9604_error_t DevIridium9604::setAPN(sfe_string_t apn, uint8_t cid, IRIDIUM_9604_pdp_type pdpType)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char pdpStr[8];

  memset(pdpStr, 0, 8);

  if (cid >= 8)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_PDP_DEF) + strlen(apn.c_str()) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  switch (pdpType)
  {
  case PDP_TYPE_INVALID:
    free(command);
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
    break;
  case PDP_TYPE_IP:
    memcpy(pdpStr, "IP", 2);
    break;
  case PDP_TYPE_NONIP:
    memcpy(pdpStr, "NONIP", 5);
    break;
  case PDP_TYPE_IPV4V6:
    memcpy(pdpStr, "IPV4V6", 6);
    break;
  case PDP_TYPE_IPV6:
    memcpy(pdpStr, "IPV6", 4);
    break;
  default:
    free(command);
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
    break;
  }
  if (apn.length() == 0)
  {
    if (_printDebug == true)
      debugPrintln("setAPN: nullptr");
    sprintf(command, "%s=%d,\"%s\",\"\"", IRIDIUM_9604_MESSAGE_PDP_DEF,
            cid, pdpStr);
  }
  else
  {
    if (_printDebug == true)
    {
      debugPrint("setAPN: ");
      debugPrintln(apn.c_str());
    }
    sprintf(command, "%s=%d,\"%s\",\"%s\"", IRIDIUM_9604_MESSAGE_PDP_DEF,
            cid, pdpStr, apn.c_str());
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);

  return err;
}

// Return the Access Point Name and IP address for the chosen context identifier
IRIDIUM_9604_error_t DevIridium9604::getAPN(int cid, sfe_string_t *apn, sfe_ip_address_t *ip, IRIDIUM_9604_pdp_type* pdpType)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if (cid > IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_PDP_DEF) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_MESSAGE_PDP_DEF);

  response = iridium_calloc_char(1024);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT, 1024);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    // Example:
    // +CGDCONT: 0,"IP","payandgo.o2.co.uk","0.0.0.0",0,0,0,0,0,0,0,0,0,0
    // +CGDCONT: 1,"IP","payandgo.o2.co.uk.mnc010.mcc234.gprs","10.160.182.234",0,0,0,2,0,0,0,0,0,0
	int rcid = -1;
    char *searchPtr = response;

    bool keepGoing = true;
    while (keepGoing == true)
    {
      int scanned = 0;
      // Find the first/next occurrence of +CGDCONT:
      searchPtr = strstr(searchPtr, "+CGDCONT:");
      if (searchPtr != nullptr)
      {
        char strPdpType[10];
        char strApn[128];
        int ipOct[4];

        searchPtr += strlen("+CGDCONT:"); // Point to the cid
        while (*searchPtr == ' ') searchPtr++; // skip spaces
        scanned = sscanf(searchPtr, "%d,\"%[^\"]\",\"%[^\"]\",\"%d.%d.%d.%d",
        &rcid, strPdpType, strApn,
				&ipOct[0], &ipOct[1], &ipOct[2], &ipOct[3]);
        if ((scanned == 7) && (rcid == cid)) {
          if (apn) *apn = strApn;
          for (int o = 0; ip && (o < 4); o++)
          {
            (*ip)[o] = (uint8_t)ipOct[o];
          }
          if (pdpType) {
            *pdpType = (0 == strcmp(strPdpType, "IPV4V6"))  ? PDP_TYPE_IPV4V6 :
                       (0 == strcmp(strPdpType, "IPV6"))    ? PDP_TYPE_IPV6 :
                       (0 == strcmp(strPdpType, "IP"))	    ? PDP_TYPE_IP :
                                                              PDP_TYPE_INVALID;
          }
          keepGoing = false;
        }
      }
      else // We don't have a match so let's clear the APN and IP address
      {
        if (apn) *apn = "";
        if (pdpType) *pdpType = PDP_TYPE_INVALID;
        if (ip) *ip = {0, 0, 0, 0};
        keepGoing = false;
      }
    }
  }
  else
  {
    err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getSimStatus(sfe_string_t* code)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_SIMPIN) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_SIMPIN);
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    char c[16];
    char *searchPtr = strstr(response, "+CPIN:");
    if (searchPtr != nullptr) {
      searchPtr += strlen("+CPIN:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%15s\r\n", c);
    }
    if (scanned == 1)
    {
      if(code)
        *code = c;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setSimPin(sfe_string_t pin)
{
  IRIDIUM_9604_error_t err;
  char *command;
  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_SIMPIN) + 4 + pin.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_COMMAND_SIMPIN, pin.c_str());
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setSIMstateReportingMode(int mode)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SIM_STATE) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_SIM_STATE, mode);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getSIMstateReportingMode(int *mode)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  int m;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SIM_STATE) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_SIM_STATE);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    char *searchPtr = strstr(response, "+USIMSTAT:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USIMSTAT:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d\r\n", &m);
    }
    if (scanned == 1)
    {
      *mode = m;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

static const char *PPP_L2P[5] = {
    "",
    "PPP",
    "M-HEX",
    "M-RAW_IP",
    "M-OPT-PPP",
};

IRIDIUM_9604_error_t DevIridium9604::enterPPP(uint8_t cid, char dialing_type_char,
                                  unsigned long dialNumber, DevIridium9604::IRIDIUM_9604_l2p_t l2p)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if ((dialing_type_char != 0) && (dialing_type_char != 'T') &&
      (dialing_type_char != 'P'))
  {
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_ENTER_PPP) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (dialing_type_char != 0)
  {
    sprintf(command, "%s%c*%lu**%s*%u#", IRIDIUM_9604_MESSAGE_ENTER_PPP, dialing_type_char,
            dialNumber, PPP_L2P[l2p], (unsigned int)cid);
  }
  else
  {
    sprintf(command, "%s*%lu**%s*%u#", IRIDIUM_9604_MESSAGE_ENTER_PPP,
            dialNumber, PPP_L2P[l2p], (unsigned int)cid);
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_CONNECT, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

// Parse a quoted string at *p: "...". Copies up to destSize - 1 characters (truncating longer strings) and
// null-terminates dest. On success, *p points to the character after the closing quote. The string can be empty
static bool parseQuotedString(char **p, char *dest, size_t destSize)
{
  if ((p == nullptr) || (*p == nullptr) || (**p != '"') || (dest == nullptr) || (destSize == 0))
    return false;
  char *start = *p + 1;
  char *end = strchr(start, '"');
  if (end == nullptr)
    return false;
  size_t len = (size_t)(end - start);
  if (len > destSize - 1)
    len = destSize - 1;
  memcpy(dest, start, len);
  dest[len] = '\0';
  *p = end + 1;
  return true;
}

uint8_t DevIridium9604::getOperators(struct operator_stats *opRet, int maxOps)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  uint8_t opsSeen = 0;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_OPERATOR_SELECTION) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=?", IRIDIUM_9604_OPERATOR_SELECTION);

  int responseSize = (maxOps + 1) * 48;
  response = iridium_calloc_char(responseSize);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // AT+COPS maximum response time is 3 minutes (180000 ms)
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_3_MIN_TIMEOUT, responseSize);

  // Sample responses:
  // +COPS: (3,"Verizon Wireless","VzW","311480",8),,(0,1,2,3,4),(0,1,2)
  // +COPS: (1,"313 100","313 100","313100",8),(2,"AT&T","AT&T","310410",8),(3,"311 480","311 480","311480",8),,(0,1,2,3,4),(0,1,2)

  if (_printDebug == true)
  {
    debugPrint("getOperators: Response: {");
    debugPrint(response);
    debugPrintln("}");
  }

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *opBegin;
    char *opEnd;
    int op = 0;
    int stat;
    char longOp[26];
    char shortOp[11];
    int act;
    unsigned long numOp;

    opBegin = response;

    for (; op < maxOps; op++)
    {
      opBegin = strchr(opBegin, '(');
      if (opBegin == nullptr)
        break;
      opEnd = strchr(opBegin, ')');
      if (opEnd == nullptr)
        break;

      // Parse (<stat>,"<long>","<short>","<numeric>",<AcT>). The names can be empty: the Iridium 9604 returns
      // e.g. (0,"","","23432",7) for a network it has no name for. (The SARA-R5 library used sscanf with %[^"],
      // which does not match an empty string - so the scan stopped at the first unnamed network - and did not
      // limit the name lengths.) Names longer than the buffers are truncated
      bool parsed = false;
      char *p = opBegin + 1;
      char *endPtr;
      stat = (int)strtol(p, &endPtr, 10);
      if ((endPtr != p) && (*endPtr == ','))
      {
        char numeric[16];
        p = endPtr + 1;
        bool ok = parseQuotedString(&p, longOp, sizeof(longOp)) && (*p++ == ',');
        ok = ok && parseQuotedString(&p, shortOp, sizeof(shortOp)) && (*p++ == ',');
        ok = ok && parseQuotedString(&p, numeric, sizeof(numeric)) && (*p++ == ',');
        if (ok)
        {
          numOp = strtoul(numeric, nullptr, 10);
          act = (int)strtol(p, &endPtr, 10);
          parsed = (endPtr != p) && (endPtr <= opEnd);
        }
      }
      if (parsed)
      {
        opRet[op].stat = stat;
        opRet[op].longOp = (sfe_string_t)(longOp);
        opRet[op].shortOp = (sfe_string_t)(shortOp);
        opRet[op].numOp = numOp;
        opRet[op].act = act;
        opsSeen += 1;
      }
      // TODO: Search for other possible patterns here
      else
      {
        break; // Break out if pattern doesn't match.
      }
      opBegin = opEnd + 1; // Move opBegin to beginning of next value
    }
  }

  free(command);
  free(response);

  return opsSeen;
}

IRIDIUM_9604_error_t DevIridium9604::registerOperator(struct operator_stats oper)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_OPERATOR_SELECTION) + 24);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=1,2,\"%lu\"", IRIDIUM_9604_OPERATOR_SELECTION, oper.numOp);

  // AT+COPS maximum response time is 3 minutes (180000 ms)
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_3_MIN_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::automaticOperatorSelection()
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_OPERATOR_SELECTION) + 6);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=0,0", IRIDIUM_9604_OPERATOR_SELECTION);

  // AT+COPS maximum response time is 3 minutes (180000 ms)
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_3_MIN_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getOperator(sfe_string_t *oper)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  char *searchPtr;
  char mode;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_OPERATOR_SELECTION) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_OPERATOR_SELECTION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // AT+COPS maximum response time is 3 minutes (180000 ms)
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_3_MIN_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    searchPtr = strstr(response, "+COPS:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+COPS:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      mode = *searchPtr;              // Read first char -- should be mode
      if (mode == '2')                // Check for de-register
      {
        err = IRIDIUM_9604_ERROR_DEREGISTERED;
      }
      // Otherwise if it's default, manual, set-only, or automatic
      else if ((mode == '0') || (mode == '1') || (mode == '3') || (mode == '4'))
      {
        *oper = "";
        searchPtr = strchr(searchPtr, '\"'); // Move to first quote
        if (searchPtr == nullptr)
        {
          err = IRIDIUM_9604_ERROR_DEREGISTERED;
        }
        else
        {
          while ((*(++searchPtr) != '\"') && (*searchPtr != '\0'))
          {
            *oper += *(searchPtr);
          }
        }
        if (_printDebug == true)
        {
          debugPrint("getOperator: ");
          debugPrintln(oper->c_str());
        }
      }
    }
  }

  free(response);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::deregisterOperator(void)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_OPERATOR_SELECTION) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=2", IRIDIUM_9604_OPERATOR_SELECTION);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_3_MIN_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::activatePDPcontext(bool status, int cid)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (cid >= IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (cid == -1)
    sprintf(command, "%s=%d", IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE, status);
  else
    sprintf(command, "%s=%d,%d", IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE, status, cid);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getDefaultPDPcontext(int *cid, int *preferredProtocol)
{
  // AT+UDCONF=19 -> +UDCONF: 19,<cid>,<preferred_protocol_type>
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if (cid == nullptr)
    return IRIDIUM_9604_ERROR_INVALID;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_UD_CONFIGURATION) + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=19", IRIDIUM_9604_UD_CONFIGURATION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int param = 0, cidRead = 0, protocol = 0;
    int scanNum = 0;
    char *searchPtr = strstr(response, "+UDCONF:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UDCONF:");
      while (*searchPtr == ' ')
        searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,%d,%d", &param, &cidRead, &protocol);
    }
    if ((scanNum < 2) || (param != 19))
    {
      if (_printDebug == true)
      {
        debugPrint("getDefaultPDPcontext: error: scanNum is ");
        debugPrintln(scanNum);
      }
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
    else
    {
      *cid = cidRead;
      if ((preferredProtocol != nullptr) && (scanNum == 3))
        *preferredProtocol = protocol;
    }
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getPDPcontextState(int cid, bool *active)
{
  // AT+CGACT? -> one line per defined context: +CGACT: <cid>,<state>
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if (active == nullptr)
    return IRIDIUM_9604_ERROR_INVALID;
  *active = false;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE);

  int responseSize = 1024; // Up to 11 contexts: "+CGACT: <cid>,<state>\r\n" each
  response = iridium_calloc_char(responseSize);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT, responseSize);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = response;
    while ((searchPtr = strstr(searchPtr, "+CGACT:")) != nullptr)
    {
      searchPtr += strlen("+CGACT:");
      while (*searchPtr == ' ')
        searchPtr++; // skip spaces
      int cidRead = -1, state = 0;
      if ((sscanf(searchPtr, "%d,%d", &cidRead, &state) == 2) && (cidRead == cid))
      {
        *active = (state == 1);
        break;
      }
    }
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getPDPaddress(int cid, sfe_ip_address_t *address)
{
  // AT+CGPADDR=<cid> -> +CGPADDR: <cid>,"<PDP_addr_1>"[,"<PDP_addr_2>"]
  // For an IPv4v6 context, PDP_addr_1 is the IPv4 address. The address is empty if the context is not active
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  if (address == nullptr)
    return IRIDIUM_9604_ERROR_INVALID;
  sfe_ip_address_t emptyAddress = {0, 0, 0, 0};
  *address = emptyAddress;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_PDP_ADDRESS) + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_MESSAGE_PDP_ADDRESS, cid);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int cidRead = -1;
    int ip[4];
    int scanNum = 0;
    char *searchPtr = strstr(response, "+CGPADDR:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+CGPADDR:");
      while (*searchPtr == ' ')
        searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,\"%d.%d.%d.%d\"", &cidRead, &ip[0], &ip[1], &ip[2], &ip[3]);
    }
    if ((scanNum < 1) || (cidRead != cid))
    {
      if (_printDebug == true)
      {
        debugPrint("getPDPaddress: error: scanNum is ");
        debugPrintln(scanNum);
      }
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
    else if (scanNum == 5) // An IPv4 address. (Otherwise: no address, or IPv6 only - leave 0.0.0.0)
    {
      sfe_ip_address_t tempAddress = {(uint8_t)ip[0], (uint8_t)ip[1], (uint8_t)ip[2], (uint8_t)ip[3]};
      *address = tempAddress;
    }
  }

  free(command);
  free(response);
  return err;
}
