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
 * @file Iridium_9604_General.cpp
 *
 * General AT commands: identification, clock, CellTime, GPIO, MNO profile, RAT
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 */

#include "Iridium_9604.h"

using namespace SparkFun_Iridium_9604;

IRIDIUM_9604_error_t DevIridium9604::enableEcho(bool enable)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_ECHO) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s%d", IRIDIUM_9604_COMMAND_ECHO, enable ? 1 : 0);
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setErrorReporting(uint8_t mode)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if (mode > 2)
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_CMEE) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%u", IRIDIUM_9604_COMMAND_CMEE, (unsigned int)mode);
  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

sfe_string_t DevIridium9604::getManufacturerID(void)
{
  char *response;
  char idResponse[16] = {0x00}; // E.g. u-blox
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_MANU_ID,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%15s\r\n", idResponse) != 1)
    {
      memset(idResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::getModelID(void)
{
  char *response;
  char idResponse[32] = {0x00}; // E.g. Iridium 960410M8Q
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_MODEL_ID,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%31s\r\n", idResponse) != 1)
    {
      memset(idResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::getFirmwareVersion(void)
{
  char *response;
  char idResponse[16] = {0x00}; // E.g. 11.40
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_FW_VER_ID,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%15s\r\n", idResponse) != 1)
    {
      memset(idResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::getSerialNo(void)
{
  char *response;
  char idResponse[32] = {0x00}; // E.g. 357520070120767
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_SERIAL_NO,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%31s\r\n", idResponse) != 1)
    {
      memset(idResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::getIMEI(void)
{
  char *response;
  char imeiResponse[32] = {0x00}; // E.g. 004999010640000
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_IMEI,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%31s\r\n", imeiResponse) != 1)
    {
      memset(imeiResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(imeiResponse);
}

sfe_string_t DevIridium9604::getIMSI(void)
{
  char *response;
  char imsiResponse[32] = {0x00}; // E.g. 222107701772423
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_IMSI,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (sscanf(response, "\r\n%31s\r\n", imsiResponse) != 1)
    {
      memset(imsiResponse, 0, 16);
    }
  }
  free(response);
  return sfe_string_t(imsiResponse);
}

sfe_string_t DevIridium9604::getCCID(void)
{
  char *response;
  char ccidResponse[32] = {0x00}; // E.g. +CCID: 8939107900010087330
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_CCID,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = strstr(response, "\r\n+CCID:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("\r\n+CCID:"); // Move searchPtr to first character - probably a space
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      if (sscanf(searchPtr, "%31s", ccidResponse) != 1)
      {
        ccidResponse[0] = 0;
      }
    }
  }
  free(response);
  return sfe_string_t(ccidResponse);
}

sfe_string_t DevIridium9604::getSubscriberNo(void)
{
  char *response;
  char idResponse[128] = {0x00}; // E.g. +CNUM: "ABCD . AAA","123456789012",129
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_CNUM,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_10_SEC_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = strstr(response, "\r\n+CNUM:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("\r\n+CNUM:"); // Move searchPtr to first character - probably a space
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      if (sscanf(searchPtr, "%127s", idResponse) != 1)
      {
        idResponse[0] = 0;
      }
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::getCapabilities(void)
{
  char *response;
  char idResponse[128] = {0x00}; // E.g. +GCAP: +FCLASS, +CGSM
  IRIDIUM_9604_error_t err;

  response = iridium_calloc_char(minimumResponseAllocation);

  err = sendCommandWithResponse(IRIDIUM_9604_COMMAND_REQ_CAP,
                                IRIDIUM_9604_RESPONSE_OK_OR_ERROR, response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = strstr(response, "\r\n+GCAP:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("\r\n+GCAP:"); // Move searchPtr to first character - probably a space
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      if (sscanf(searchPtr, "%127s", idResponse) != 1)
      {
        idResponse[0] = 0;
      }
    }
  }
  free(response);
  return sfe_string_t(idResponse);
}

sfe_string_t DevIridium9604::clock(void)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  char *clockBegin;
  char *clockEnd;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_CLOCK) + 2);
  if (command == nullptr)
    return "";
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_CLOCK);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return "";
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return "";
  }

  // Response format: \r\n+CCLK: "YY/MM/DD,HH:MM:SS-TZ"\r\n\r\nOK\r\n
  clockBegin = strchr(response, '\"'); // Find first quote
  if (clockBegin == nullptr)
  {
    free(command);
    free(response);
    return "";
  }
  clockBegin += 1;                     // Increment pointer to begin at first number
  clockEnd = strchr(clockBegin, '\"'); // Find last quote
  if (clockEnd == nullptr)
  {
    free(command);
    free(response);
    return "";
  }
  *(clockEnd) = '\0'; // Set last quote to null char -- end string

  sfe_string_t clock = sfe_string_t(clockBegin); // Extract the clock as a sfe_string_t _before_ freeing response

  free(command);
  free(response);

  return (clock);
}

IRIDIUM_9604_error_t DevIridium9604::clock(uint8_t *y, uint8_t *mo, uint8_t *d,
                               uint8_t *h, uint8_t *min, uint8_t *s, int8_t *tz)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  char tzPlusMinus;
  int scanNum = 0;

  int iy, imo, id, ih, imin, is, itz;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_CLOCK) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_CLOCK);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format (if TZ is negative): \r\n+CCLK: "YY/MM/DD,HH:MM:SS-TZ"\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    char *searchPtr = strstr(response, "+CCLK:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+CCLK:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanNum = sscanf(searchPtr, "\"%d/%d/%d,%d:%d:%d%c%d\"\r\n",
               &iy, &imo, &id, &ih, &imin, &is, &tzPlusMinus, &itz);
    }
    if (scanNum == 8)
    {
      *y = iy;
      *mo = imo;
      *d = id;
      *h = ih;
      *min = imin;
      *s = is;
      if (tzPlusMinus == '-')
        *tz = 0 - itz;
      else
        *tz = itz;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setClock(sfe_string_t theTime)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_CLOCK) + theTime.length() + 8);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=\"%s\"", IRIDIUM_9604_COMMAND_CLOCK, theTime.c_str());

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);
  return err;
}

void DevIridium9604::autoTimeZoneForBegin(bool tz)
{
  _autoTimeZoneForBegin = tz;
}

IRIDIUM_9604_error_t DevIridium9604::setUtimeMode(IRIDIUM_9604_utime_mode_t mode, IRIDIUM_9604_utime_sensor_t sensor)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_REQUEST_TIME) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (mode == IRIDIUM_9604_UTIME_MODE_STOP) // stop UTIME does not require a sensor
    sprintf(command, "%s=%d", IRIDIUM_9604_GNSS_REQUEST_TIME, mode);
  else
    sprintf(command, "%s=%d,%d", IRIDIUM_9604_GNSS_REQUEST_TIME, mode, sensor);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getUtimeMode(IRIDIUM_9604_utime_mode_t *mode, IRIDIUM_9604_utime_sensor_t *sensor)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  IRIDIUM_9604_utime_mode_t m;
  IRIDIUM_9604_utime_sensor_t s;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_REQUEST_TIME) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_GNSS_REQUEST_TIME);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: \r\n+UTIME: <mode>[,<sensor>]\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int mStore, sStore, scanned = 0;
    char *searchPtr = strstr(response, "+UTIME:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UTIME:"); // Move searchPtr to first character - probably a space
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d,%d\r\n", &mStore, &sStore);
    }
    m = (IRIDIUM_9604_utime_mode_t)mStore;
    s = (IRIDIUM_9604_utime_sensor_t)sStore;
    if (scanned == 2)
    {
      *mode = m;
      *sensor = s;
    }
    else if (scanned == 1)
    {
      *mode = m;
      *sensor = IRIDIUM_9604_UTIME_SENSOR_NONE;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setUtimeIndication(IRIDIUM_9604_utime_urc_configuration_t config)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_TIME_INDICATION) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_GNSS_TIME_INDICATION, config);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getUtimeIndication(IRIDIUM_9604_utime_urc_configuration_t *config)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  IRIDIUM_9604_utime_urc_configuration_t c;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_TIME_INDICATION) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_GNSS_TIME_INDICATION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: \r\n+UTIMEIND: <mode>\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int cStore, scanned = 0;
    char *searchPtr = strstr(response, "+UTIMEIND:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UTIMEIND:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d\r\n", &cStore);
    }
    c = (IRIDIUM_9604_utime_urc_configuration_t)cStore;
    if (scanned == 1)
    {
      *config = c;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setUtimeConfiguration(int32_t offsetNanoseconds, int32_t offsetSeconds)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_TIME_CONFIGURATION) + 48);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d,%d", IRIDIUM_9604_GNSS_TIME_CONFIGURATION, (int)offsetNanoseconds, (int)offsetSeconds);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getUtimeConfiguration(int32_t *offsetNanoseconds, int32_t *offsetSeconds)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;

  int ons;
  int os;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_GNSS_TIME_CONFIGURATION) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_GNSS_TIME_CONFIGURATION);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  // Response format: \r\n+UTIMECFG: <offset_nano>,<offset_sec>\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int scanned = 0;
    char *searchPtr = strstr(response, "+UTIMECFG:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+UTIMECFG:"); //  Move searchPtr to first char
      while (*searchPtr == ' ') searchPtr++; // skip spaces
      scanned = sscanf(searchPtr, "%d,%d\r\n", &ons, &os);
    }
    if (scanned == 2)
    {
      *offsetNanoseconds = ons;
      *offsetSeconds = os;
    }
    else
      err = IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE;
  }

  free(command);
  free(response);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::autoTimeZone(bool enable)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_AUTO_TZ) + 3);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_COMMAND_AUTO_TZ, enable ? 1 : 0);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  free(command);
  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setGpioMode(IRIDIUM_9604_gpio_t gpio,
                                     IRIDIUM_9604_gpio_mode_t mode, int value)
{
  IRIDIUM_9604_error_t err;
  char *command;

  // Example command: AT+UGPIOC=16,2
  // Example command: AT+UGPIOC=23,0,1
  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_GPIO) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (mode == GPIO_OUTPUT)
    sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_COMMAND_GPIO, gpio, mode, value);
  else
    sprintf(command, "%s=%d,%d", IRIDIUM_9604_COMMAND_GPIO, gpio, mode);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);

  free(command);

  return err;
}

DevIridium9604::IRIDIUM_9604_gpio_mode_t DevIridium9604::getGpioMode(IRIDIUM_9604_gpio_t gpio)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  char gpioChar[4];
  char *gpioStart;
  int gpioMode;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_GPIO) + 2);
  if (command == nullptr)
    return GPIO_MODE_INVALID;
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_GPIO);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return GPIO_MODE_INVALID;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return GPIO_MODE_INVALID;
  }

  sprintf(gpioChar, "%d", gpio);          // Convert GPIO to char array
  gpioStart = strstr(response, gpioChar); // Find first occurence of GPIO in response

  if (gpioStart == nullptr) {
    free(command);
    free(response);
    return GPIO_MODE_INVALID; // If not found return invalid
  }
  scanf(gpioStart, "%*d,%d\r\n", &gpioMode);
  free(command);
  free(response);

  return (IRIDIUM_9604_gpio_mode_t)gpioMode;
}

IRIDIUM_9604_error_t DevIridium9604::functionality(IRIDIUM_9604_functionality_t function)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_FUNC) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_COMMAND_FUNC, function);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_3_MIN_TIMEOUT);

  free(command);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setMNOprofile(mobile_network_operator_t mno, bool autoReset, bool urcNotification)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_MNO) + 9);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  if (mno == MNO_SIM_ICCID) // Only add autoReset and urcNotification if mno is MNO_SIM_ICCID
    sprintf(command, "%s=%d,%d,%d", IRIDIUM_9604_COMMAND_MNO, (uint8_t)mno, (uint8_t)autoReset, (uint8_t)urcNotification);
  else
    sprintf(command, "%s=%d", IRIDIUM_9604_COMMAND_MNO, (uint8_t)mno);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::getMNOprofile(mobile_network_operator_t *mno)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  mobile_network_operator_t o;
  int d;
  int r;
  int u;
  int oStore;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_MNO) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_MNO);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    free(command);
    free(response);
    return err;
  }

  int scanned = 0;
  char *searchPtr = strstr(response, "+UMNOPROF:");
  if (searchPtr != nullptr)
  {
    searchPtr += strlen("+UMNOPROF:"); //  Move searchPtr to first char
    while (*searchPtr == ' ') searchPtr++; // skip spaces
    scanned = sscanf(searchPtr, "%d,%d,%d,%d", &oStore, &d, &r, &u);
  }
  o = (mobile_network_operator_t)oStore;

  if (scanned >= 1)
  {
    if (_printDebug == true)
    {
      debugPrint("getMNOprofile: MNO is: ");
      debugPrintln(o);
    }
    *mno = o;
  }
  else
  {
    err = IRIDIUM_9604_ERROR_INVALID;
  }

  free(command);
  free(response);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setBaud(unsigned long baud)
{
  IRIDIUM_9604_error_t err;
  char *command;
  int b = 0;

  // Error check -- ensure supported baud
  for (; b < NUM_SUPPORTED_BAUD; b++)
  {
    if (IRIDIUM_9604_SUPPORTED_BAUD[b] == baud)
    {
      break;
    }
  }
  if (b >= NUM_SUPPORTED_BAUD)
  {
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;
  }

  // Construct command
  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_BAUD) + 7 + 12);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%lu", IRIDIUM_9604_COMMAND_BAUD, baud);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_SET_BAUD_TIMEOUT);

  free(command);

  return err;
}

IRIDIUM_9604_error_t DevIridium9604::setFlowControl(IRIDIUM_9604_flow_control_t value)
{
  IRIDIUM_9604_error_t err;
  char *command;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_FLOW_CONTROL) + 16);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s%d", IRIDIUM_9604_FLOW_CONTROL, value);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT);

  free(command);

  return err;
}

// Radio Access Technology (+URAT) - new for the Iridium 9604
// 7: LTE Cat M1 (factory-programmed value); 10: Satellite. Only single-RAT behaviour is supported.
// From the 9604 Software Developer Guide: set the module to minimum functionality (AT+CFUN=0) before changing
// the RAT selection; reboot the module (AT+CFUN=16) to make the setting effective.
IRIDIUM_9604_error_t DevIridium9604::setRAT(IRIDIUM_9604_rat_t rat, bool autoReboot)
{
  IRIDIUM_9604_error_t err;
  char *command;

  if ((rat != IRIDIUM_9604_RAT_LTE_CAT_M1) && (rat != IRIDIUM_9604_RAT_SATELLITE))
    return IRIDIUM_9604_ERROR_UNEXPECTED_PARAM;

  // Check the currently selected RAT. Don't change it if we don't need to
  if (getRAT() == rat)
  {
    if (_printDebug == true)
      debugPrintln("setRAT: the requested RAT is already selected");
    return IRIDIUM_9604_ERROR_SUCCESS;
  }

  // Set the module to minimum functionality so we can change the RAT
  err = functionality(MINIMUM_FUNCTIONALITY);
  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
      debugPrintln("setRAT: could not set minimum functionality");
    return err;
  }

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_RAT) + 6);
  if (command == nullptr)
    return IRIDIUM_9604_ERROR_OUT_OF_MEMORY;
  sprintf(command, "%s=%d", IRIDIUM_9604_COMMAND_RAT, (int)rat);

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                nullptr, IRIDIUM_9604_10_SEC_TIMEOUT);
  free(command);

  if (err != IRIDIUM_9604_ERROR_SUCCESS)
  {
    if (_printDebug == true)
      debugPrintln("setRAT: +URAT failed");
    functionality(FULL_FUNCTIONALITY); // Try to restore full functionality
    return err;
  }

  if (autoReboot)
  {
    // Reboot the module (AT+CFUN=16) to make the change of RAT selection effective
    err = reset();
    if (err != IRIDIUM_9604_ERROR_SUCCESS)
    {
      if (_printDebug == true)
        debugPrintln("setRAT: reset failed");
    }
  }

  return err;
}

IRIDIUM_9604_rat_t DevIridium9604::getRAT(void)
{
  IRIDIUM_9604_error_t err;
  char *command;
  char *response;
  IRIDIUM_9604_rat_t rat = IRIDIUM_9604_RAT_INVALID;

  command = iridium_calloc_char(strlen(IRIDIUM_9604_COMMAND_RAT) + 2);
  if (command == nullptr)
    return IRIDIUM_9604_RAT_INVALID;
  sprintf(command, "%s?", IRIDIUM_9604_COMMAND_RAT);

  response = iridium_calloc_char(minimumResponseAllocation);
  if (response == nullptr)
  {
    free(command);
    return IRIDIUM_9604_RAT_INVALID;
  }

  err = sendCommandWithResponse(command, IRIDIUM_9604_RESPONSE_OK_OR_ERROR,
                                response, IRIDIUM_9604_10_SEC_TIMEOUT);

  // Response format: \r\n+URAT: 10\r\n\r\nOK\r\n
  if (err == IRIDIUM_9604_ERROR_SUCCESS)
  {
    int r = -1;
    char *searchPtr = strstr(response, "+URAT:");
    if (searchPtr != nullptr)
    {
      searchPtr += strlen("+URAT:"); // Move searchPtr to first char
      while (*searchPtr == ' ')
        searchPtr++; // skip spaces
      if (sscanf(searchPtr, "%d", &r) == 1)
        rat = (IRIDIUM_9604_rat_t)r;
    }
  }

  free(command);
  free(response);
  return rat;
}
