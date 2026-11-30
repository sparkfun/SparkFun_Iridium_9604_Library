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
 * @file Iridium_9604_Sockets.cpp
 *
 * Internet protocol transport layer (LTE-M): TCP and UDP sockets
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

int DevIridium9604::socketOpen(IRIDIUM_9604_socket_protocol_t protocol, unsigned int localPort)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  int sockId = -1;
  char *responseStart;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_CREATE_SOCKET) + 10);
  if (command == nullptr)
    return -1;
  if (localPort == 0)
    sprintf(command, "%s=%d", IRIDIUM_9604_CREATE_SOCKET, (int)protocol);
  else
    sprintf(command, "%s=%d,%d", IRIDIUM_9604_CREATE_SOCKET, (int)protocol, localPort);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    if (_printDebug == true)
      debugPrintln("socketOpen: Fail: nullptr response");
    free(command);
    return -1;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("socketOpen: Fail: Error: ");
      debugPrint(err);
      debugPrint("  Response: {");
      debugPrint(response);
      debugPrintln("}");
    }
    free(command);
    free(response);
    return -1;
  }

  responseStart = strstr(response, "+USOCR:");
  if (responseStart == nullptr)
  {
    if (_printDebug == true)
    {
      debugPrint("socketOpen: Failure: {");
      debugPrint(response);
      debugPrintln("}");
    }
    free(command);
    free(response);
    return -1;
  }

  responseStart += strlen("+USOCR:"); //  Move searchPtr to first char
  while (*responseStart == ' ') responseStart++; // skip spaces
  if ((sscanf(responseStart, "%d", &sockId) != 1) || (sockId < 0) || (sockId >= IRIDIUM_9604_NUM_SOCKETS))
  {
    if (_printDebug == true)
    {
      debugPrint("socketOpen: invalid socket: {");
      debugPrint(response);
      debugPrintln("}");
    }
    free(command);
    free(response);
    return -1;
  }
  _lastSocketProtocol[sockId] = (int)protocol;

  free(command);
  free(response);

  return sockId;
}

IRIDIUM_9604_error_t DevIridium9604::socketSetSecure(int profile, bool secure, int secprofile)
{
  IRIDIUM_9604_error_t err;
  char *command = iridium_calloc_char(strlen(IRIDIUM_9604_SECURE_SOCKET) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if ((secprofile == -1) || !secure) sprintf(command, "%s=%d,%d", IRIDIUM_9604_SECURE_SOCKET, profile, secure);
  else sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_SECURE_SOCKET, profile, secure, secprofile);
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketClose(int socket, unsigned long timeout)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_CLOSE_SOCKET) + 10);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  // The SARA-R5 library closed the socket asynchronously (AT+USOCL=<socket>,1) when the timeout was short (during
  // init()). The Iridium 9604 does not support the <async_close> parameter: AT+USOCL=<socket>,1 returns
  // "+CME ERROR: operation not supported" (9604 AT manual, +USOCL notes). Always close synchronously
  sprintf(command, "%s=%d", IRIDIUM_9604_CLOSE_SOCKET, socket);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, timeout);

  if ((err != IRIDIUM_9604_ERROR_SUCCESS) && (_printDebug == true))
  {
    int socketError = socketGetLastError(); // Read the error first, so its debug messages are not mixed into this one
    debugPrint("socketClose: Error: ");
    debugPrintln(socketError);
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketConnect(int socket, const char *address,
                                       unsigned int port)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_CONNECT_SOCKET) + strlen(address) + 11);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,\"%s\",%d", IRIDIUM_9604_CONNECT_SOCKET, socket, address, port);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr, IRIDIUM_9604_IP_CONNECT_TIMEOUT);

  free(command);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketConnect(int socket, sfe_ip_address_t address,
                                       unsigned int port)
{
  char *charAddress = iridium_calloc_char(16);
  if (charAddress == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  memset(charAddress, 0, 16);
  sprintf(charAddress, "%d.%d.%d.%d", address[0], address[1], address[2], address[3]);

  return (socketConnect(socket, (const char *)charAddress, port));
}

IRIDIUM_9604_error_t DevIridium9604::socketWrite(int socket, const char *str, int len)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_WRITE_SOCKET) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }
  int dataLen = len == -1 ? strlen(str) : len;
  sprintf(command, "%s=%d,%d", IRIDIUM_9604_WRITE_SOCKET, socket, dataLen);

  err = sendCommandWithResponse(command, "@", response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT * 5);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    unsigned long writeDelay = sfe_millis();
    while (sfe_millis() < (writeDelay + 50))
      sfe_delay(1); //u-blox specification says to wait 50ms after receiving "@" to write data.

    if (len == -1)
    {
      if (_printDebug == true)
      {
        debugPrint("socketWrite: writing: ");
        debugPrintln(str);
      }
      hwPrint(str);
    }
    else
    {
      if (_printDebug == true)
      {
        debugPrint("socketWrite: writing ");
        debugPrint(len);
        debugPrintln(" bytes");
      }
      hwWriteData(str, len);
    }

    err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_SOCKET_WRITE_TIMEOUT);
  }

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
    {
      debugPrint("socketWrite: Error: ");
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

IRIDIUM_9604_error_t DevIridium9604::socketWrite(int socket, sfe_string_t str)
{
  return socketWrite(socket, str.c_str(), str.length());
}

IRIDIUM_9604_error_t DevIridium9604::socketWriteUDP(int socket, const char *address, int port, const char *str, int len)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int dataLen = len == -1 ? strlen(str) : len;

  command = iridium_calloc_char(64);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s=%d,\"%s\",%d,%d", IRIDIUM_9604_WRITE_UDP_SOCKET,
          socket, address, port, dataLen);
  err = sendCommandWithResponse(command, "@", response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT * 5);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (len == -1) //If binary data we need to send a length.
    {
      hwPrint(str);
    }
    else
    {
      hwWriteData(str, len);
    }
    err = waitForResponse(IRIDIUM_9604_RESPONSE_OK, IRIDIUM_9604_RESPONSE_ERROR, IRIDIUM_9604_SOCKET_WRITE_TIMEOUT);
  }
  else
  {
    if (_printDebug == true)
      debugPrint("socketWriteUDP: Error: ");
    if (_printDebug == true)
      debugPrintln(socketGetLastError());
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketWriteUDP(int socket, sfe_ip_address_t address, int port, const char *str, int len)
{
  char *charAddress = iridium_calloc_char(16);
  if (charAddress == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  memset(charAddress, 0, 16);
  sprintf(charAddress, "%d.%d.%d.%d", address[0], address[1], address[2], address[3]);

  return (socketWriteUDP(socket, (const char *)charAddress, port, str, len));
}

IRIDIUM_9604_error_t DevIridium9604::socketWriteUDP(int socket, sfe_string_t address, int port, sfe_string_t str)
{
  return socketWriteUDP(socket, address.c_str(), port, str.c_str(), str.length());
}

IRIDIUM_9604_error_t DevIridium9604::socketRead(int socket, int length, char *readDest, int *bytesRead)
{
  char *command;
  char *response;
  char *strBegin;
  int readIndexTotal = 0;
  int readIndexThisRead = 0;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int readLength = 0;
  int socketStore = 0;
  int bytesLeftToRead = length;
  int bytesToRead;

  // Set *bytesRead to zero
  if (bytesRead != nullptr)
    *bytesRead = 0;

  // Check if length is zero
  if (length == 0)
  {
    if (_printDebug == true)
      debugPrint("socketRead: length is 0! Call socketReadAvailable?");
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  // Allocate memory for the command
  command = iridium_calloc_char(strlen(IRIDIUM_9604_READ_SOCKET) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // Allocate memory for the response
  // We only need enough to read _maxSocketRead bytes - not the whole thing
  int responseLength = _maxSocketRead + strlen(IRIDIUM_9604_READ_SOCKET) + minimumResponseAllocation;
  response = iridium_calloc_char(responseLength);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // If there are more than _maxSocketRead (1024) bytes to be read,
  // we need to do multiple reads to get all the data

  while (bytesLeftToRead > 0)
  {
    if (bytesLeftToRead > _maxSocketRead) // Limit a single read to _maxSocketRead
      bytesToRead = _maxSocketRead;
    else
      bytesToRead = bytesLeftToRead;

    sprintf(command, "%s=%d,%d", IRIDIUM_9604_READ_SOCKET, socket, bytesToRead);

    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT, responseLength);

    if (err != IRIDIUM_9604_ERROR_SUCCESS)
    {
      if (_printDebug == true)
      {
        debugPrint("socketRead: sendCommandWithResponse err ");
        debugPrintln(err);
      }
      free(command);
      free(response);
      return err;
    }

    // Extract the data
    char *searchPtr = strstr(response, "+USORD:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USORD:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,%d",
                        &socketStore, &readLength);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("socketRead: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    // Check that readLength == bytesToRead
    if (readLength != bytesToRead)
    {
      if (_printDebug == true)
      {
        debugPrint("socketRead: length mismatch! bytesToRead=");
        debugPrint(bytesToRead);
        debugPrint(" readLength=");
        debugPrintln(readLength);
      }
    }

    // Check that readLength > 0
    if (readLength == 0)
    {
      if (_printDebug == true)
      {
        debugPrintln("socketRead: zero length!");
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_ZERO_READ_LENGTH;
    }

    // Find the first double-quote:
    strBegin = strchr(searchPtr, '\"');

    if (strBegin == nullptr)
    {
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    // Now copy the data into readDest
    readIndexThisRead = 1; // Start after the quote
    while (readIndexThisRead < (readLength + 1))
    {
      readDest[readIndexTotal] = strBegin[readIndexThisRead];
      readIndexTotal++;
      readIndexThisRead++;
    }

    if (_printDebug == true)
      debugPrintln("socketRead: success");

    // Update *bytesRead
    if (bytesRead != nullptr)
      *bytesRead = readIndexTotal;

    // How many bytes are left to read?
    // This would have been bytesLeftToRead -= bytesToRead
    // Except the SARA can potentially return less data than requested...
    // So we need to subtract readLength instead.
    bytesLeftToRead -= readLength;
    if (_printDebug == true)
    {
      if (bytesLeftToRead > 0)
      {
        debugPrint("socketRead: multiple read. bytesLeftToRead: ");
        debugPrintln(bytesLeftToRead);
      }
    }
  } // /while (bytesLeftToRead > 0)

  free(command);
  free(response);

  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::socketReadAvailable(int socket, int *length)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int readLength = 0;
  int socketStore = 0;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_READ_SOCKET) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,0", IRIDIUM_9604_READ_SOCKET, socket);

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
    char *searchPtr = strstr(response, "+USORD:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USORD:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,%d",
                        &socketStore, &readLength);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("socketReadAvailable: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *length = readLength;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketReadUDP(int socket, int length, char *readDest,
                                      sfe_ip_address_t *remoteIPAddress, int *remotePort, int *bytesRead)
{
  char *command;
  char *response;
  char *strBegin;
  int readIndexTotal = 0;
  int readIndexThisRead = 0;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int remoteIPstore[4] = { 0, 0, 0, 0 };
  int portStore = 0;
  int readLength = 0;
  int socketStore = 0;
  int bytesLeftToRead = length;
  int bytesToRead;

  // Set *bytesRead to zero
  if (bytesRead != nullptr)
    *bytesRead = 0;

  // Check if length is zero
  if (length == 0)
  {
    if (_printDebug == true)
      debugPrint("socketReadUDP: length is 0! Call socketReadAvailableUDP?");
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  // Allocate memory for the command
  command = iridium_calloc_char(strlen(IRIDIUM_9604_READ_UDP_SOCKET) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  // Allocate memory for the response
  // We only need enough to read _maxSocketRead bytes - not the whole thing
  int responseLength = _maxSocketRead + strlen(IRIDIUM_9604_READ_UDP_SOCKET) + minimumResponseAllocation;
  response = iridium_calloc_char(responseLength);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  // If there are more than _maxSocketRead (1024) bytes to be read,
  // we need to do multiple reads to get all the data

  while (bytesLeftToRead > 0)
  {
    if (bytesLeftToRead > _maxSocketRead) // Limit a single read to _maxSocketRead
      bytesToRead = _maxSocketRead;
    else
      bytesToRead = bytesLeftToRead;

    sprintf(command, "%s=%d,%d", IRIDIUM_9604_READ_UDP_SOCKET, socket, bytesToRead);

    err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                  IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT, responseLength);

    if (err != IRIDIUM_9604_ERROR_SUCCESS)
    {
      if (_printDebug == true)
      {
        debugPrint("socketReadUDP: sendCommandWithResponse err ");
        debugPrintln(err);
      }
      free(command);
      free(response);
      return err;
    }

    // Extract the data
    char *searchPtr = strstr(response, "+USORF:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USORF:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,\"%d.%d.%d.%d\",%d,%d",
                        &socketStore, &remoteIPstore[0], &remoteIPstore[1], &remoteIPstore[2], &remoteIPstore[3],
                        &portStore, &readLength);
    }
    if (scanNum != 7)
    {
      if (_printDebug == true)
      {
        debugPrint("socketReadUDP: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    // Check that readLength == bytesToRead
    if (readLength != bytesToRead)
    {
      if (_printDebug == true)
      {
        debugPrint("socketReadUDP: length mismatch! bytesToRead=");
        debugPrint(bytesToRead);
        debugPrint(" readLength=");
        debugPrintln(readLength);
      }
    }

    // Check that readLength > 0
    if (readLength == 0)
    {
      if (_printDebug == true)
      {
        debugPrintln("socketRead: zero length!");
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_ZERO_READ_LENGTH;
    }

    // Find the third double-quote
    strBegin = strchr(searchPtr, '\"');
    strBegin = strchr(strBegin + 1, '\"');
    strBegin = strchr(strBegin + 1, '\"');

    if (strBegin == nullptr)
    {
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    // Now copy the data into readDest
    readIndexThisRead = 1; // Start after the quote
    while (readIndexThisRead < (readLength + 1))
    {
      readDest[readIndexTotal] = strBegin[readIndexThisRead];
      readIndexTotal++;
      readIndexThisRead++;
    }

    // If remoteIPaddress is not nullptr, copy the remote IP address
    if (remoteIPAddress != nullptr)
    {
      sfe_ip_address_t tempAddress;
      for (int i = 0; i <= 3; i++)
      {
        tempAddress[i] = (uint8_t)remoteIPstore[i];
      }
      *remoteIPAddress = tempAddress;
    }

    // If remotePort is not nullptr, copy the remote port
    if (remotePort != nullptr)
    {
      *remotePort = portStore;
    }

    if (_printDebug == true)
      debugPrintln("socketReadUDP: success");

    // Update *bytesRead
    if (bytesRead != nullptr)
      *bytesRead = readIndexTotal;

    // How many bytes are left to read?
    // This would have been bytesLeftToRead -= bytesToRead
    // Except the SARA can potentially return less data than requested...
    // So we need to subtract readLength instead.
    bytesLeftToRead -= readLength;
    if (_printDebug == true)
    {
      if (bytesLeftToRead > 0)
      {
        debugPrint("socketReadUDP: multiple read. bytesLeftToRead: ");
        debugPrintln(bytesLeftToRead);
      }
    }
  } // /while (bytesLeftToRead > 0)

  free(command);
  free(response);

  return IRIDIUM_9604_ERROR_SUCCESS;
}

IRIDIUM_9604_error_t DevIridium9604::socketReadAvailableUDP(int socket, int *length)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int readLength = 0;
  int socketStore = 0;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_READ_UDP_SOCKET) + 32);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,0", IRIDIUM_9604_READ_UDP_SOCKET, socket);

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
    char *searchPtr = strstr(response, "+USORF:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USORF:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,%d",
                        &socketStore, &readLength);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("socketReadAvailableUDP: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *length = readLength;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketListen(int socket, unsigned int port)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_LISTEN_SOCKET) + 9);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d", IRIDIUM_9604_LISTEN_SOCKET, socket, port);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketDirectLinkMode(int socket)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_DIRECT_LINK) + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_SOCKET_DIRECT_LINK, socket);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_CONNECT, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketDirectLinkTimeTrigger(int socket, unsigned long timerTrigger)
{
  // valid range is 0 (trigger disabled), 100-120000
  if (!((timerTrigger == 0) || ((timerTrigger >= 100) && (timerTrigger <= 120000))))
    return IRIDIUM_9604_ERROR_ERROR;

  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_UD_CONFIGURATION) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=5,%d,%ld", IRIDIUM_9604_UD_CONFIGURATION, socket, timerTrigger);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketDirectLinkDataLengthTrigger(int socket, int dataLengthTrigger)
{
  // valid range is 0, 3-1472 for UDP
  if (!((dataLengthTrigger == 0) || ((dataLengthTrigger >= 3) && (dataLengthTrigger <= 1472))))
    return IRIDIUM_9604_ERROR_ERROR;

  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_UD_CONFIGURATION) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=6,%d,%d", IRIDIUM_9604_UD_CONFIGURATION, socket, dataLengthTrigger);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketDirectLinkCharacterTrigger(int socket, int characterTrigger)
{
  // The allowed range is -1, 0-255, the factory-programmed value is -1; -1 means trigger disabled.
  if (!((characterTrigger >= -1) && (characterTrigger <= 255)))
    return IRIDIUM_9604_ERROR_ERROR;

  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_UD_CONFIGURATION) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=7,%d,%d", IRIDIUM_9604_UD_CONFIGURATION, socket, characterTrigger);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::socketDirectLinkCongestionTimer(int socket, unsigned long congestionTimer)
{
  // valid range is 0, 1000-72000
  if (!((congestionTimer == 0) || ((congestionTimer >= 1000) && (congestionTimer <= 72000))))
    return IRIDIUM_9604_ERROR_ERROR;

  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_UD_CONFIGURATION) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=8,%d,%ld", IRIDIUM_9604_UD_CONFIGURATION, socket, congestionTimer);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, nullptr,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketType(int socket, IRIDIUM_9604_socket_protocol_t *protocol)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,0", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,0,%d",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketType: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *protocol = (IRIDIUM_9604_socket_protocol_t)paramVal;
    if ((socketStore >= 0) && (socketStore < IRIDIUM_9604_NUM_SOCKETS))
      _lastSocketProtocol[socketStore] = paramVal;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketLastError(int socket, int *error)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,1", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,1,%d",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketLastError: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *error = paramVal;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketTotalBytesSent(int socket, uint32_t *total)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  long unsigned int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,2", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,2,%lu",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketTotalBytesSent: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *total = (uint32_t)paramVal;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketTotalBytesReceived(int socket, uint32_t *total)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  long unsigned int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,3", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,3,%lu",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketTotalBytesReceived: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *total = (uint32_t)paramVal;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketRemoteIPAddress(int socket, sfe_ip_address_t *address, int *port)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  int paramVals[5];

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,4", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,4,\"%d.%d.%d.%d\",%d",
                        &socketStore,
                        &paramVals[0], &paramVals[1], &paramVals[2], &paramVals[3],
                        &paramVals[4]);
    }
    if (scanNum != 6)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketRemoteIPAddress: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    sfe_ip_address_t tempAddress = { (uint8_t)paramVals[0], (uint8_t)paramVals[1],
                              (uint8_t)paramVals[2], (uint8_t)paramVals[3] };
    *address = tempAddress;
    *port = paramVals[4];
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketStatusTCP(int socket, IRIDIUM_9604_tcp_socket_status_t *status)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,10", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,10,%d",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketStatusTCP: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *status = (IRIDIUM_9604_tcp_socket_status_t)paramVal;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::querySocketOutUnackData(int socket, uint32_t *total)
{
  char *command;
  char *response;
  IRIDIUM_9604_error_t err;
  int scanNum = 0;
  int socketStore = 0;
  long unsigned int paramVal;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_SOCKET_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,11", IRIDIUM_9604_SOCKET_CONTROL, socket);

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
    char *searchPtr = strstr(response, "+USOCTL:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOCTL:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "%d,11,%lu",
                        &socketStore, &paramVal);
    }
    if (scanNum != 2)
    {
      if (_printDebug == true)
      {
        debugPrint("querySocketOutUnackData: error: scanNum is ");
        debugPrintln(scanNum);
      }
      free(command);
      free(response);
      return IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
    }

    *total = (uint32_t)paramVal;
  }

  free(command);
  free(response);

  return err;
}

//Issues command to get last socket error, then prints to serial. Also updates rx/backlog buffers.
int DevIridium9604::socketGetLastError()
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  int errorCode = -1;

  command = iridium_calloc_char(64);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  sprintf(command, "%s", IRIDIUM_9604_GET_ERROR);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response,
                                IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = strstr(response, "+USOER:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+USOER:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      sscanf(searchPtr, "%d", &errorCode);
    }
  }

  free(command);
  free(response);

  return errorCode;
}

sfe_ip_address_t DevIridium9604::lastRemoteIP(void)
{
  return _lastRemoteIP;
}
