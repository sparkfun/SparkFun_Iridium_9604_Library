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
 * @file Iridium_9604_SMS.cpp
 *
 * SMS - Short Messages Service (LTE-M)
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

IRIDIUM_9604_error_t DevIridium9604::setSMSMessageFormat(IRIDIUM_9604_message_format_t textMode)
{
  char *command;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_MESSAGE_FORMAT) + 4);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_MESSAGE_FORMAT,
          (textMode == IRIDIUM_9604_MESSAGE_FORMAT_TEXT) ? 1 : 0);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::sendSMS(sfe_string_t number, sfe_string_t message)
{
  char *command;
  char *messageCStr;
  char *numberCStr;
  IRIDIUM_9604_error_t err;

  numberCStr = iridium_calloc_char(number.length() + 2);
  if (numberCStr == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  memcpy(numberCStr, number.c_str(), number.length() + 1);

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SEND_TEXT) + strlen(numberCStr) + 8);
  if (command != nullptr)
  {
    sprintf(command, "%s=\"%s\"", IRIDIUM_9604_SEND_TEXT, numberCStr);

    err = sendCommandWithResponse(command, ">", nullptr,
                                  IRIDIUM_9604_3_MIN_TIMEOUT);
    free(command);
    free(numberCStr);
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
      return err;

    messageCStr = iridium_calloc_char(message.length() + 2); // +2: room for the CTRL-Z and the NULL
    if (messageCStr == nullptr)
    {
      hwWrite(ASCII_CTRL_Z);
      return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
    }
    memcpy(messageCStr, message.c_str(), message.length() + 1);
    messageCStr[message.length()] = ASCII_CTRL_Z;

    err = sendCommandWithResponse(messageCStr, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                  nullptr, IRIDIUM_9604_3_MIN_TIMEOUT, minimumResponseAllocation, NOT_AT_COMMAND);

    free(messageCStr);
  }
  else
  {
    free(numberCStr);
    err = IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getPreferredMessageStorage(int *used, int *total, sfe_string_t memory)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  int u;
  int t;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_PREF_MESSAGE_STORE) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_PREF_MESSAGE_STORE, memory.c_str());

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_3_MIN_TIMEOUT);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return err;
  }

  int scanned = 0;
  char *searchPtr = strstr(response, "+CPMS:");
  if (searchPtr != nullptr)
  {
    searchPtr += strlen("+CPMS:"); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
    scanned = sscanf(searchPtr, "%d,%d", &u, &t);
  }
  if (scanned == 2)
  {
    if (_printDebug == true)
    {
      debugPrint("getPreferredMessageStorage: memory1 (read and delete): ");
      debugPrint(memory.c_str());
      debugPrint(" used: ");
      debugPrint(u);
      debugPrint(" total: ");
      debugPrintln(t);
    }
    *used = u;
    *total = t;
  }
  else
  {
    err = IRIDIUM_9604_ERROR_INVALID;
  }

  free(response);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::readSMSmessage(int location, sfe_string_t *unread, sfe_string_t *from, sfe_string_t *dateTime, sfe_string_t *message)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_READ_TEXT_MESSAGE) + 5);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_READ_TEXT_MESSAGE, location);

  response = iridium_calloc_char(1024);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_10_SEC_TIMEOUT, 1024);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = response;

    // Find the first occurrence of +CMGR:
    searchPtr = strstr(searchPtr, "+CMGR:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+CMGR:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      int pointer = 0;
      while ((*(++searchPtr) != '\"') && (*searchPtr != '\0') && (pointer < 12))
      {
        *unread += *(searchPtr);
        pointer++;
      }
      if ((*searchPtr == '\0') || (pointer == 12))
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      // Search to the next quote
      searchPtr = strchr(++searchPtr, '\"');
      if (searchPtr == nullptr)
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      pointer = 0;
      while ((*(++searchPtr) != '\"') && (*searchPtr != '\0') && (pointer < 24))
      {
        *from += *(searchPtr);
        pointer++;
      }
      if ((*searchPtr == '\0') || (pointer == 24))
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      // Skip two commas, then search to the next quote. (Check each step: the SARA-R5 library did not, so an
      // unexpected response could dereference a null pointer)
      searchPtr = strchr(++searchPtr, ',');
      if (searchPtr != nullptr)
        searchPtr = strchr(++searchPtr, ',');
      if (searchPtr != nullptr)
        searchPtr = strchr(++searchPtr, '\"');
      if (searchPtr == nullptr)
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      pointer = 0;
      while ((*(++searchPtr) != '\"') && (*searchPtr != '\0') && (pointer < 24))
      {
        *dateTime += *(searchPtr);
        pointer++;
      }
      if ((*searchPtr == '\0') || (pointer == 24))
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      // The message text starts on the next line and runs up to the final "OK". It can contain new lines: the SARA-R5
      // library stopped at the first CR or LF, losing the rest of a multi-line message (seen on the Iridium 9604 with an
      // operator message which contained a blank line). Copy everything up to the final result code, and remove the
      // trailing CR / LF characters
      searchPtr = strchr(++searchPtr, '\n');
      char *textEnd = nullptr;
      if (searchPtr != nullptr)
      {
        searchPtr++; // First character of the text
        // Find the last "\nOK" - the final result code
        for (char *okPtr = strstr(searchPtr, "\nOK"); okPtr != nullptr; okPtr = strstr(okPtr + 1, "\nOK"))
          textEnd = okPtr;
      }
      if ((searchPtr == nullptr) || (textEnd == nullptr))
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      while ((textEnd > searchPtr) && ((*(textEnd - 1) == '\r') || (*(textEnd - 1) == '\n')))
        textEnd--;
      if ((textEnd - searchPtr) > 512)
      {
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }
      while (searchPtr < textEnd)
        *message += *(searchPtr++);
    }
    else
    {
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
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

IRIDIUM_9604_error_t DevIridium9604::deleteSMSmessage(int location, int deleteFlag)
{
  char *command;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_DELETE_MESSAGE) + 12);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (deleteFlag == 0)
    sprintf(command, "%s=%d", IRIDIUM_9604_DELETE_MESSAGE, location);
  else
    sprintf(command, "%s=%d,%d", IRIDIUM_9604_DELETE_MESSAGE, location, deleteFlag);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_55_SECS_TIMEOUT);

  free(command);
  return err;
}
