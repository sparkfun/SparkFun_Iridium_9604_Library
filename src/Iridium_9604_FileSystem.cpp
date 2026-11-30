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
 * @file Iridium_9604_FileSystem.cpp
 *
 * File system
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

// OK for text files. But will fail with binary files (containing \0) on some platforms.
IRIDIUM_9604_error_t DevIridium9604::appendFileContents(sfe_string_t filename, const char *str, int len)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_DOWNLOAD_FILE) + filename.length() + 10);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  int dataLen = len == -1 ? strlen(str) : len;
  sprintf(command, "%s=\"%s\",%d", IRIDIUM_9604_FILE_SYSTEM_DOWNLOAD_FILE, filename.c_str(), dataLen);

  err = sendCommandWithResponse(command, ">", response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT*2);

  unsigned long writeDelay = sfe_millis();
  while (sfe_millis() < (writeDelay + 50))
    sfe_delay(1); //uBlox specification says to wait 50ms after receiving "@" to write data.

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("fileDownload: writing ");
      debugPrint(dataLen);
      debugPrintln(" bytes");
    }
    hwWriteData(str, dataLen);

    err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT*5);
  }
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("fileDownload: Error: ");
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

IRIDIUM_9604_error_t DevIridium9604::appendFileContents(sfe_string_t filename, sfe_string_t str)
{
    return appendFileContents(filename, str.c_str(), str.length());
}

// OK for text files. But will fail with binary files (containing \0) on some platforms.
IRIDIUM_9604_error_t DevIridium9604::getFileContents(sfe_string_t filename, sfe_string_t *contents)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  // Start by getting the file size so we know in advance how much data to expect
  int fileSize = 0;
  err = getFileSize(filename, &fileSize);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: getFileSize returned err ");
      debugPrintln(err);
    }
    return err;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_READ_FILE) + filename.length() + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_FILE_SYSTEM_READ_FILE, filename.c_str());

  response = iridium_calloc_char(fileSize + minimumResponseAllocation);
  if (response == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: response alloc failed: ");
      debugPrintln(fileSize + minimumResponseAllocation);
    }
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // A large file will completely fill the backlog buffer - but it will be pruned afterwards
  // Note to self: if the file contents contain "OK\r\n" sendCommandWithResponse will return true too early...
  // To try and avoid this, look for \"\r\nOK\r\n
  const char fileReadTerm[] = "\r\nOK\r\n"; // The Iridium 9604 returns "\"\r\n\r\nOK\r\n" (confirmed on hardware)
  err = sendCommandWithResponse(command, fileReadTerm,
                                response, (5 * IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT),
                                (fileSize + minimumResponseAllocation));

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: sendCommandWithResponse returned err ");
      debugPrintln(err);
    }
    free(command);
    free(response);
    return err;
  }

  // Response format: \r\n+URDFILE: "filename",36,"these bytes are the data of the file"\r\n\r\nOK\r\n
  int scanned = 0;
  int readFileSize = 0;
  char *searchPtr = strstr(response, "+URDFILE:");
  if (searchPtr != nullptr)
  {
    searchPtr = strchr(searchPtr, '\"'); // Find the first quote
    searchPtr = strchr(++searchPtr, '\"'); // Find the second quote

    scanned = sscanf(searchPtr, "\",%d,", &readFileSize); // Get the file size (again)
    if (scanned == 1)
    {
      searchPtr = strchr(++searchPtr, '\"'); // Find the third quote

      if (searchPtr == nullptr)
      {
        if (_printDebug == true)
        {
          debugPrintln("getFileContents: third quote not found!");
        }
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }

      int bytesRead = 0;

      while (bytesRead < readFileSize)
      {
        searchPtr++; // Increment searchPtr then copy file char into contents
      // Important Note: some implementations of concat, like the one on ESP32, are binary-compatible.
      // But some, like SAMD, are not. They use strlen or strcpy internally - which don't like \0's.
      // The only true binary-compatible solution is to use getFileContents(sfe_string_t filename, char *contents)...
        *contents += *(searchPtr); // Append file char to contents
        bytesRead++;
      }
      if (_printDebug == true)
      {
        debugPrint("getFileContents: total bytes read: ");
        debugPrintln(bytesRead);
      }
      err = IRIDIUM_9604_ERROR_SUCCESS;
    }
    else
    {
      if (_printDebug == true)
      {
        debugPrint("getFileContents: sscanf failed! scanned is ");
        debugPrintln(scanned);
      }
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
  }
  else
  {
    if (_printDebug == true)
      debugPrintln("getFileContents: strstr failed!");
    err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

// OK for binary files. Make sure contents can hold the entire file. Get the size first with getFileSize.
IRIDIUM_9604_error_t DevIridium9604::getFileContents(sfe_string_t filename, char *contents)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  // Start by getting the file size so we know in advance how much data to expect
  int fileSize = 0;
  err = getFileSize(filename, &fileSize);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: getFileSize returned err ");
      debugPrintln(err);
    }
    return err;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_READ_FILE) + filename.length() + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_FILE_SYSTEM_READ_FILE, filename.c_str());

  response = iridium_calloc_char(fileSize + minimumResponseAllocation);
  if (response == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: response alloc failed: ");
      debugPrintln(fileSize + minimumResponseAllocation);
    }
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // A large file will completely fill the backlog buffer - but it will be pruned afterwards
  // Note to self: if the file contents contain "OK\r\n" sendCommandWithResponse will return true too early...
  // To try and avoid this, look for \"\r\n\r\nOK\r\n. The Iridium 9604 returns a blank line between the data and the OK
  // (confirmed on hardware). (The SARA-R5 terminator \"\r\nOK\r\n never matched: the read timed out)
  const char fileReadTerm[] = "\"\r\n\r\nOK\r\n";
  err = sendCommandWithResponse(command, fileReadTerm,
                                response, (5 * IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT),
                                (fileSize + minimumResponseAllocation));

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileContents: sendCommandWithResponse returned err ");
      debugPrintln(err);
    }
    free(command);
    free(response);
    return err;
  }

  // Response format: \r\n+URDFILE: "filename",36,"these bytes are the data of the file"\r\n\r\nOK\r\n
  int scanned = 0;
  int readFileSize = 0;
  char *searchPtr = strstr(response, "+URDFILE:");
  if (searchPtr != nullptr)
  {
    searchPtr = strchr(searchPtr, '\"'); // Find the first quote
    searchPtr = strchr(++searchPtr, '\"'); // Find the second quote

    scanned = sscanf(searchPtr, "\",%d,", &readFileSize); // Get the file size (again)
    if (scanned == 1)
    {
      searchPtr = strchr(++searchPtr, '\"'); // Find the third quote

      if (searchPtr == nullptr)
      {
        if (_printDebug == true)
        {
          debugPrintln("getFileContents: third quote not found!");
        }
        free(command);
        free(response);
        return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
      }

      int bytesRead = 0;

      while (bytesRead < readFileSize)
      {
        searchPtr++; // Increment searchPtr then copy file char into contents
        contents[bytesRead] = *searchPtr; // Append file char to contents
        bytesRead++;
      }
      if (_printDebug == true)
      {
        debugPrint("getFileContents: total bytes read: ");
        debugPrintln(bytesRead);
      }
      err = IRIDIUM_9604_ERROR_SUCCESS;
    }
    else
    {
      if (_printDebug == true)
      {
        debugPrint("getFileContents: sscanf failed! scanned is ");
        debugPrintln(scanned);
      }
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }
  }
  else
  {
    if (_printDebug == true)
      debugPrintln("getFileContents: strstr failed!");
    err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getFileBlock(const sfe_string_t& filename, char* buffer, size_t offset, size_t requestedLength, size_t& bytesRead)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  bytesRead = 0;
  if (filename.length() < 1 || buffer == nullptr || requestedLength < 1)
  {
      return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  // The data is read directly from the UART (IridiumDeviceBus)
  if (_sfeBus == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrintln("getFileBlock: no communication bus!");
    }
    return IRIDIUM_9604_ERROR_INVALID;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_READ_BLOCK) + filename.length() + 28);
  if (command == nullptr)
  {
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  sprintf(command, "%s=\"%s\",%lu,%lu", IRIDIUM_9604_FILE_SYSTEM_READ_BLOCK, filename.c_str(), (unsigned long) offset, (unsigned long) requestedLength);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileBlock: response alloc failed: ");
      debugPrintln(minimumResponseAllocation);
    }
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // Send command and wait for some response
  // Response format: \r\n+URDBLOCK: "filename",64000,"these bytes are the data of the file block"\r\n\r\nOK\r\n
  sendCommand(command, true);
  err = waitForResponse(IRIDIUM_9604_FILE_SYSTEM_READ_BLOCK, IRIDIUM_9604_RESPONSE_ERROR, 5 * IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileBlock: waitForResponse returned err ");
      debugPrintln(err);
    }
    free(command);
    free(response);
    return err;
  }

  // Skip the filename in quotes and get the data length index
  char ch;
  int quoteCount = 0;
  size_t lengthIndex = 0;
  unsigned long startTime = sfe_millis();
  while ((quoteCount < 3) && (bytesRead < (minimumResponseAllocation - 1)) && ((sfe_millis() - startTime) < IRIDIUM_9604_10_SEC_TIMEOUT))
  {
    uint8_t c;
    if (_sfeBus->readBytes(&c, 1) != 1)
    {
      sfe_yield();
      continue;
    }
    ch = (char)c;
    response[bytesRead++] = ch;
    if (ch == '"')
    {
      quoteCount++;
    }
    else if (ch == ',' && lengthIndex == 0 && quoteCount == 2)
    {
      lengthIndex = bytesRead;
    }
  }
  response[bytesRead] = 0; // Make response a null-terminated string
  if ((quoteCount < 3) || (bytesRead < 2))
  {
    if (_printDebug == true)
      debugPrintln("getFileBlock: timeout or unexpected response");
    free(command);
    free(response);
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }
  response[bytesRead - 2] = 0; // Terminate response string right after block length
  size_t data_length = strtoul(&response[lengthIndex], nullptr, 10);
  if (data_length > requestedLength) // Don't overflow the buffer
    data_length = requestedLength;

  // Read file block data directly into supplied buffer
  bytesRead = 0;
  size_t bytesRemaining = data_length;
  startTime = sfe_millis();
  while ((bytesRead < data_length) && ((sfe_millis() - startTime) < IRIDIUM_9604_10_SEC_TIMEOUT))
  {
    // Reading a block at a time seems more reliable than reading a byte at a time.
    size_t rc = _sfeBus->readBytes((uint8_t *)&buffer[bytesRead], bytesRemaining);
    if (rc == 0)
      sfe_yield();
    else
      startTime = sfe_millis(); // Restart the timeout each time data arrives
    bytesRead += rc;
    bytesRemaining -= rc;
  }

  // Read rest of response until \r\nOK\r\n
  err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileBlock: waitForResponse returned err ");
      debugPrintln(err);
    }
    free(command);
    free(response);
    return err;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getFileSize(sfe_string_t filename, int *size)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_LIST_FILES) + filename.length() + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=2,\"%s\"", IRIDIUM_9604_FILE_SYSTEM_LIST_FILES, filename.c_str());

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileSize: Fail: Error: ");
      debugPrint(err);
      debugPrint("  Response: {");
      debugPrint(response);
      debugPrintln("}");
    }
    free(command);
    free(response);
    return err;
  }

  char *responseStart = strstr(response, "+ULSTFILE:");
  if (responseStart == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("getFileSize: Failure: {");
      debugPrint(response);
      debugPrintln("}");
    }
    free(command);
    free(response);
    return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  int fileSize;
  responseStart += strlen("+ULSTFILE:"); //  Move searchPtr to first char
  while (*responseStart == ' ') responseStart++; // skip spaces
  sscanf(responseStart, "%d", &fileSize);
  *size = fileSize;

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::deleteFile(sfe_string_t filename)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FILE_SYSTEM_DELETE_FILE) + filename.length() + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_FILE_SYSTEM_DELETE_FILE, filename.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("deleteFile: Fail: Error: ");
      debugPrintln(err);
    }
  }

  free(command);
  return err;
}
