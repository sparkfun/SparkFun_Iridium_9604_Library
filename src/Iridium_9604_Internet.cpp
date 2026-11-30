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
 * @file Iridium_9604_Internet.cpp
 *
 * Internet services (LTE-M): ping, HTTP, MQTT, FTP and security profiles
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

IRIDIUM_9604_error_t DevIridium9604::ping(sfe_string_t remote_host, int retry, int p_size,
                              unsigned long timeout, int ttl)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_PING_COMMAND) + 48 +
                                remote_host.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\",%d,%d,%ld,%d", IRIDIUM_9604_PING_COMMAND,
          remote_host.c_str(), retry, p_size, timeout, ttl);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::resetHTTPprofile(int profile)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_HTTP_PROFILE, profile);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPserverIPaddress(int profile, sfe_ip_address_t address)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 64);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%d.%d.%d.%d\"", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_SERVER_IP,
          address[0], address[1], address[2], address[3]);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPserverName(int profile, sfe_string_t server)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 12 + server.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_SERVER_NAME,
          server.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPusername(int profile, sfe_string_t username)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 12 + username.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_USERNAME,
          username.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPpassword(int profile, sfe_string_t password)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 12 + password.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_PASSWORD,
          password.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPauthentication(int profile, bool authenticate)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_AUTHENTICATION,
          authenticate);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPserverPort(int profile, int port)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_SERVER_PORT,
          port);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPcustomHeader(int profile, sfe_string_t header)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 12 + header.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_ADD_CUSTOM_HEADERS,
          header.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setHTTPsecure(int profile, bool secure, int secprofile)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROFILE) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if ((secprofile == -1) || !secure) 
      sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_SECURE,
          secure);
  else sprintf(command, "%s=%d,%d,%d,%d", IRIDIUM_9604_HTTP_PROFILE, profile, IRIDIUM_9604_HTTP_OP_CODE_SECURE,
        secure, secprofile);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendHTTPGET(int profile, sfe_string_t path, sfe_string_t responseFilename)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_COMMAND) + 24 +
                                path.length() + responseFilename.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\",\"%s\"", IRIDIUM_9604_HTTP_COMMAND, profile, IRIDIUM_9604_HTTP_COMMAND_GET,
          path.c_str(), responseFilename.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendHTTPPOSTdata(int profile, sfe_string_t path, sfe_string_t responseFilename,
                                          sfe_string_t data, IRIDIUM_9604_http_content_types_t httpContentType)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_COMMAND) + 24 +
                                path.length() + responseFilename.length() + data.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\",\"%s\",\"%s\",%d", IRIDIUM_9604_HTTP_COMMAND, profile, IRIDIUM_9604_HTTP_COMMAND_POST_DATA,
          path.c_str(), responseFilename.c_str(), data.c_str(), httpContentType);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendHTTPPOSTfile(int profile, sfe_string_t path, sfe_string_t responseFilename,
                                          sfe_string_t requestFile, IRIDIUM_9604_http_content_types_t httpContentType)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (profile >= IRIDIUM_9604_NUM_HTTP_PROFILES)
    return IRIDIUM_9604_ERROR_ERROR;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_COMMAND) + 24 +
                                path.length() + responseFilename.length() + requestFile.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\",\"%s\",\"%s\",%d", IRIDIUM_9604_HTTP_COMMAND, profile, IRIDIUM_9604_HTTP_COMMAND_POST_FILE,
          path.c_str(), responseFilename.c_str(), requestFile.c_str(), httpContentType);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getHTTPprotocolError(int profile, int *error_class, int *error_code)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  int rprofile, eclass, ecode;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_HTTP_PROTOCOL_ERROR) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_HTTP_PROTOCOL_ERROR, profile);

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
    char *searchPtr = strstr(response, "+UHTTPER:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UHTTPER:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d,%d,%d\r\n",
                        &rprofile, &eclass, &ecode);
    }
    if (scanned == 3)
    {
      *error_class = eclass;
      *error_code = ecode;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::nvMQTT(IRIDIUM_9604_mqtt_nv_parameter_t parameter)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_NVM) + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d", IRIDIUM_9604_MQTT_NVM, parameter);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::setMQTTclientId(const sfe_string_t& clientId)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_PROFILE) + clientId.length() + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d,\"%s\"", IRIDIUM_9604_MQTT_PROFILE, IRIDIUM_9604_MQTT_PROFILE_CLIENT_ID, clientId.c_str());
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::setMQTTserver(const sfe_string_t& serverName, int port)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_PROFILE) + serverName.length() + 16);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d,\"%s\",%d", IRIDIUM_9604_MQTT_PROFILE, IRIDIUM_9604_MQTT_PROFILE_SERVERNAME, serverName.c_str(), port);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::setMQTTcredentials(const sfe_string_t& userName, const sfe_string_t& pwd)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_PROFILE) + userName.length() + pwd.length() + 16);
    if (command == nullptr) {
        return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    }
    sprintf(command, "%s=%d,\"%s\",\"%s\"", IRIDIUM_9604_MQTT_PROFILE, IRIDIUM_9604_MQTT_PROFILE_USERNAMEPWD, userName.c_str(), pwd.c_str());
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::setMQTTsecure(bool secure, int secprofile)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_PROFILE) + 16);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    if ((secprofile == -1) || !secure) sprintf(command, "%s=%d,%d", IRIDIUM_9604_MQTT_PROFILE, IRIDIUM_9604_MQTT_PROFILE_SECURE, secure);
    else sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_MQTT_PROFILE, IRIDIUM_9604_MQTT_PROFILE_SECURE, secure, secprofile);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::connectMQTT(void)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_LOGIN);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::disconnectMQTT(void)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_LOGOUT);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::subscribeMQTTtopic(int max_Qos, const sfe_string_t& topic)
{
  IRIDIUM_9604_error_t err;
  char *command;
  command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 16 + topic.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_SUBSCRIBE, max_Qos, topic.c_str());
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::unsubscribeMQTTtopic(const sfe_string_t& topic)
{
  IRIDIUM_9604_error_t err;
  char *command;
  command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 16 + topic.length());
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,\"%s\"", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_UNSUBSCRIBE, topic.c_str());
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::readMQTT(int* pQos, sfe_string_t* pTopic, uint8_t *readDest, int readLength, int *bytesRead)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int total_length, topic_length, data_length;

  // Set *bytesRead to zero
  if (bytesRead != nullptr)
    *bytesRead = 0;

  // Allocate memory for the command
  command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 10);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // Allocate memory for the response
  int responseLength = readLength + minimumResponseAllocation;
  response = iridium_calloc_char(responseLength);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // Note to self: if the file contents contain "OK\r\n" sendCommandWithResponse will return true too early...
  // To try and avoid this, look for \"\r\n\r\nOK\r\n there is a extra \r\n beetween " and the the standard \r\nOK\r\n
  const char mqttReadTerm[] = "\"\r\n\r\nOK\r\n";
  sprintf(command, "%s=%d,%d", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_READ, 1);
  err = sendCommandWithResponse(command, mqttReadTerm, response,
                                (5 * IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT), responseLength);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("readMQTT: sendCommandWithResponse err ");
      debugPrintln(err);
    }
    free(command);
    free(response);
    return err;
  }

  // Extract the data
  char *searchPtr = strstr(response, "+UMQTTC:");
  int cmd = 0;
  if (searchPtr != nullptr)
  {
    searchPtr += strlen("+UMQTTC:"); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
    scanNum = sscanf(searchPtr, "%d,%d,%d,%d,\"%*[^\"]\",%d,\"", &cmd, pQos, &total_length, &topic_length, &data_length);
  }
  if ((scanNum != 5) || (cmd != IRIDIUM_9604_MQTT_COMMAND_READ))
  {
    if (_printDebug == true)
    {
      debugPrint("readMQTT: error: scanNum is ");
      debugPrintln(scanNum);
    }
    free(command);
    free(response);
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  err = IRIDIUM_9604_ERROR_SUCCESS;
  searchPtr = strstr(searchPtr, "\"");
  if (searchPtr!= nullptr) {
    if (pTopic) {
      searchPtr[topic_length + 1] = '\0'; // zero terminate
      *pTopic = searchPtr + 1;
      searchPtr[topic_length + 1] = '\"'; // restore
    }
    searchPtr = strstr(searchPtr + topic_length + 2, "\"");
    if (readDest && (searchPtr != nullptr) && (response + responseLength >= searchPtr + data_length + 1) && (searchPtr[data_length + 1] == '"')) {
      if (data_length > readLength) {
        data_length = readLength;
        if (_printDebug == true) {
          debugPrint("readMQTT: error: trucate message");
        }
        err = IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
      }
      memcpy(readDest, searchPtr+1, data_length);
      *bytesRead = data_length;
    } else {
      if (_printDebug == true) {
        debugPrint("readMQTT: error: message end ");
      }
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
  }
  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::mqttPublishTextMsg(const sfe_string_t& topic, const char * const msg, uint8_t qos, bool retain)
{
  if (topic.length() < 1 || msg == nullptr)
  {
    return IRIDIUM_9604_ERROR_INVALID;
  }

  IRIDIUM_9604_error_t err;

  char sanitized_msg[MAX_MQTT_DIRECT_MSG_LEN + 1];
  memset(sanitized_msg, 0, sizeof(sanitized_msg));

  // Check the message length and truncate if necessary.
  size_t msg_len = strnlen(msg, MAX_MQTT_DIRECT_MSG_LEN);
  if (msg_len > MAX_MQTT_DIRECT_MSG_LEN)
  {
    msg_len = MAX_MQTT_DIRECT_MSG_LEN;
  }

  strncpy(sanitized_msg, msg, msg_len);
  char * msg_ptr = sanitized_msg;
  while (*msg_ptr != 0)
  {
    if (*msg_ptr == '"')
    {
      *msg_ptr = ' ';
    }

    msg_ptr++;
  }

  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 20 + topic.length() + msg_len);
  if (command == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s=%d,%u,%u,0,\"%s\",\"%s\"", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_PUBLISH, qos, (retain ? 1:0), topic.c_str(), sanitized_msg);

  // The message is part of the command: AT+UMQTTC=2,<QoS>,<retain>,<hex_mode>,<topic_name>,<pub_msg> -> OK.
  // There is no ">" prompt (9604 AT manual, +UMQTTC). (The SARA-R5 library waited for a ">" and then sent the
  // message again. On the 9604 that wait timed out, after the module had already returned OK and published the
  // message, so the method returned an error.) The +UUMQTTC: 2,<result> URC follows
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::mqttPublishBinaryMsg(const sfe_string_t& topic, const char * const msg, size_t msg_len, uint8_t qos, bool retain)
{
  /*
   * The modem prints the '>' as the signal to send the binary message content.
   * at+umqttc=9,0,0,"topic",4
   *
   * >"xY"
   * OK
   *
   * +UUMQTTC: 9,1
   */
  if (topic.length() < 1|| msg == nullptr || msg_len > MAX_MQTT_DIRECT_MSG_LEN)
  {
    return IRIDIUM_9604_ERROR_INVALID;
  }

  IRIDIUM_9604_error_t err;
  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 20 + topic.length());
  if (command == nullptr)
  {
     return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s=%d,%u,%u,\"%s\",%u", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_PUBLISHBINARY, qos, (retain ? 1:0), topic.c_str(), (unsigned int)msg_len);

  sendCommand(command, true);
  err = waitForResponse(IRIDIUM_9604_RESPONSE_MORE, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    sendCommand(msg, false);
    err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  }

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::mqttPublishFromFile(const sfe_string_t& topic, const sfe_string_t& filename, uint8_t qos, bool retain)
{
  if (topic.length() < 1|| filename.length() < 1)
  {
    return IRIDIUM_9604_ERROR_INVALID;
  }

  IRIDIUM_9604_error_t err;
  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_MQTT_COMMAND) + 20 + topic.length() + filename.length());
  if (command == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s=%d,%u,%u,\"%s\",\"%s\"", IRIDIUM_9604_MQTT_COMMAND, IRIDIUM_9604_MQTT_COMMAND_PUBLISHFILE, qos, (retain ? 1:0), topic.c_str(), filename.c_str());

  sendCommand(command, true);
  err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getMQTTprotocolError(int *error_code, int *error_code2)
{
  IRIDIUM_9604_error_t err;
  char *response;

  int code, code2;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(IRIDIUM_9604_MQTT_PROTOCOL_ERROR, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    char *searchPtr = strstr(response, "+UMQTTER:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UMQTTER:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d,%d\r\n",
                        &code, &code2);
    }
    if (scanned == 2)
    {
      *error_code = code;
      *error_code2 = code2;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setFTPserver(const sfe_string_t& serverName)
{
  constexpr size_t cmd_len = 145;
  char command[cmd_len]; // long enough for AT+UFTP=1,<128 bytes>

  snprintf(command, cmd_len - 1, "%s=%d,\"%s\"", IRIDIUM_9604_FTP_PROFILE, IRIDIUM_9604_FTP_PROFILE_SERVERNAME, serverName.c_str());
  return sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                 IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
}

IRIDIUM_9604_error_t DevIridium9604::setFTPtimeouts(const unsigned int timeout, const unsigned int cmd_linger, const unsigned int data_linger)
{
  constexpr size_t cmd_len = 64;
  char command[cmd_len]; // long enough for AT+UFTP=1,<128 bytes>

  snprintf(command, cmd_len - 1, "%s=%d,%u,%u,%u", IRIDIUM_9604_FTP_PROFILE, IRIDIUM_9604_FTP_PROFILE_TIMEOUT, timeout, cmd_linger, data_linger);
  return sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                 IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
}

IRIDIUM_9604_error_t DevIridium9604::setFTPcredentials(const sfe_string_t& userName, const sfe_string_t& pwd)
{
  IRIDIUM_9604_error_t err;
  constexpr size_t cmd_len = 48;
  char command[cmd_len]; // long enough for AT+UFTP=n,<30 bytes>

  snprintf(command, cmd_len - 1, "%s=%d,\"%s\"", IRIDIUM_9604_FTP_PROFILE, IRIDIUM_9604_FTP_PROFILE_USERNAME, userName.c_str());
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    return err;
  }

  snprintf(command, cmd_len - 1, "%s=%d,\"%s\"", IRIDIUM_9604_FTP_PROFILE, IRIDIUM_9604_FTP_PROFILE_PWD, pwd.c_str());
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::connectFTP(void)
{
  constexpr size_t cmd_len = 16;
  char command[cmd_len]; // long enough for AT+UFTPC=n

  snprintf(command, cmd_len - 1, "%s=%d", IRIDIUM_9604_FTP_COMMAND, IRIDIUM_9604_FTP_COMMAND_LOGIN);
  return sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                 IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
}

IRIDIUM_9604_error_t DevIridium9604::disconnectFTP(void)
{
  constexpr size_t cmd_len = 16;
  char command[cmd_len]; // long enough for AT+UFTPC=n

  snprintf(command, cmd_len - 1, "%s=%d", IRIDIUM_9604_FTP_COMMAND, IRIDIUM_9604_FTP_COMMAND_LOGOUT);
  return sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                 IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
}

IRIDIUM_9604_error_t DevIridium9604::ftpGetFile(const sfe_string_t& filename)
{
  char * command = iridium_calloc_char(strlen(IRIDIUM_9604_FTP_COMMAND) + (2 * filename.length()) + 16);
  if (command == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s=%d,\"%s\",\"%s\"", IRIDIUM_9604_FTP_COMMAND, IRIDIUM_9604_FTP_COMMAND_GET_FILE, filename.c_str(), filename.c_str());
  //memset(response, 0, sizeof(response));
  //sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_CONNECT, response, 8000 /* ms */, response_len);
  IRIDIUM_9604_error_t err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getFTPprotocolError(int *error_code, int *error_code2)
{
  IRIDIUM_9604_error_t err;
  char *response;

  int code, code2;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(IRIDIUM_9604_FTP_PROTOCOL_ERROR, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    char *searchPtr = strstr(response, "+UFTPER:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UFTPER:"); //  Move searchPtr to first char
      while (*searchPtr == ' ')
      {
        searchPtr++; // skip spaces
      }
      scanned = sscanf(searchPtr, "%d,%d\r\n", &code, &code2);
    }

    if (scanned == 2)
    {
      *error_code = code;
      *error_code2 = code2;
    }
    else
    {
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
  }

  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::resetSecurityProfile(int secprofile)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SEC_PROFILE) + 6);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  sprintf(command, "%s=%d", IRIDIUM_9604_SEC_PROFILE, secprofile);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::configSecurityProfile(int secprofile, IRIDIUM_9604_sec_profile_parameter_t parameter, int value)
{
    IRIDIUM_9604_error_t err;
    char *command;

    command = iridium_calloc_char(strlen(IRIDIUM_9604_SEC_PROFILE) + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_SEC_PROFILE, secprofile,parameter,value);
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::configSecurityProfileString(int secprofile, IRIDIUM_9604_sec_profile_parameter_t parameter, sfe_string_t value)
{
    IRIDIUM_9604_error_t err;
    char *command;
    command = iridium_calloc_char(strlen(IRIDIUM_9604_SEC_PROFILE) + value.length() + 10);
    if (command == nullptr)
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    sprintf(command, "%s=%d,%d,\"%s\"", IRIDIUM_9604_SEC_PROFILE, secprofile,parameter,value.c_str());
    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
    free(command);
    return err;
}

IRIDIUM_9604_error_t DevIridium9604::setSecurityManager(IRIDIUM_9604_sec_manager_opcode_t opcode, IRIDIUM_9604_sec_manager_parameter_t parameter, sfe_string_t name, sfe_string_t data)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SEC_MANAGER) + name.length() + 20);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  int dataLen = data.length();
  sprintf(command, "%s=%d,%d,\"%s\",%d", IRIDIUM_9604_SEC_MANAGER, opcode, parameter, name.c_str(), dataLen);

  err = sendCommandWithResponse(command, ">", response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("dataDownload: writing ");
      debugPrint(dataLen);
      debugPrintln(" bytes");
    }
    hwWriteData(data.c_str(), dataLen);
    err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_SECURITY_RESPONSE_TIMEOUT);
  }


  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("dataDownload: Error: ");
      debugPrint(err);
      debugPrint(" => {");
      debugPrint(response);
      debugPrintln("}");
    }
  }

  free(command);
  free(response);
  return err;
}
