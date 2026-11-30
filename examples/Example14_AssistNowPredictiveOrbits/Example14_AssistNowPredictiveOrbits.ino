/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * u-blox AssistNow Predictive Orbits, with Thingstream Zero Touch Provisioning (ZTP) - using the Iridium 9604's internal GNSS
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: January 8th 2021
 * Rewritten for ZTP and Predictive Orbits by Claude, directed by Paul Clark
 *
 * The legacy u-blox AssistNow Online and Offline services (token-based) reached End of Maintenance and End of
 * Support on May 31st 2026. They are replaced by AssistNow Live Orbits (see Example13) and Predictive Orbits. These need
 * a "chipcode": credentials which are unique to each GNSS receiver. The chipcode is obtained by Zero Touch
 * Provisioning (ZTP), using the token of a Thingstream AssistNow Device Profile.
 *
 * Predictive Orbits is the replacement for AssistNow Offline: predicted orbits for up to 14 days. Download the data
 * once, store it, and use it on later days without a data connection. Predictive Orbits is free.
 *
 * This example:
 *   * Sets the module clock using NTP. The GNSS needs the time to use the Predictive Orbits data
 *   * Polls UBX-SEC-UNIQID and UBX-MON-VER from the Iridium 9604's u-blox M10 GNSS (AT+UGUBX)
 *   * Sends them, with your ZTP token, to Thingstream (HTTPS POST: AT+UHTTPC). Thingstream returns the chipcode and the
 *     AssistNow service URL
 *   * Requests 3 days of AssistNow Predictive Orbits data and the almanac (HTTPS GET). The data is stored in the
 *     module's file system - and kept. Set downloadFile to false to use the stored file
 *   * Restarts (and cold-starts) the GNSS. Sends it the time (UBX-MGA-INI-TIME_UTC), the almanac and today's Predictive
 *     Orbits (UBX-MGA-ANO) messages (AT+UGUBX)
 *   * Polls UBX-NAV-ORB and prints how many satellites have ephemeris and almanac data (and how many from AssistNow)
 *   * Polls UBX-NAV-STATUS and prints the Time To First Fix (TTFF)
 *
 * Set useAssistNow to false to see how long the first fix takes without AssistNow.
 *
 * Predictive Orbits covers GPS, Galileo and GLONASS. A Developer device can make 300 requests per month.
 * For privacy and security, this example does not print the position, the GNSS unique ID, the token or the chipcode.
 * (But the debug output - enableDebugging() - does include the GNSS unique ID and the chipcode.)
 *
 * The chipcode: this example runs ZTP every time it downloads the data, which is allowed. But the chipcode does not
 * change: it is unique to this GNSS. Saving it - and repeating ZTP only if the AssistNow data request fails - saves
 * ~6 seconds and a request. The chipcode is a credential: save it securely, e.g. in encrypted NVS on the ESP32
 * (nvs_flash with NVS encryption; Preferences on Arduino-ESP32). Do not save it in plain text, e.g. in the module's
 * file system.
 *
 * Note: this example does not validate the servers' certificates. For production, import the root CA certificate
 * (AT+USECMNG) and enable certificate validation in the security profile.
 *
 * Update secrets.h with your ZTP token. Keep it private.
 * This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

#include <stdarg.h> // For myPrintf

#include "secrets.h" // Update secrets.h with your ZTP token

// Connect to the Iridium 9604 using hardware Serial1
#if defined(ARDUINO_ARCH_STM32) && !defined(HAVE_HWSERIAL1)
  // STM32duino only creates the generic 'Serial' by default. Create a serial port on USART1 (default pins for your board)
  #if defined(STM32_CORE_VERSION_MAJOR) && (STM32_CORE_VERSION_MAJOR >= 3)
    Uart moduleSerialPort(USART1);           // STM32duino v3: Uart
  #else
    HardwareSerial moduleSerialPort(USART1); // STM32duino v2: HardwareSerial
  #endif
  #define moduleSerial moduleSerialPort
#else
  #define moduleSerial Serial1
#endif

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// Usually we would tell the library which GPIO pin to use to control the Iridium 9604 power (see below),
// but we can start the Iridium 9604 without a power pin. It just means we need to manually
// turn the power on if required! ;-D
SFE_IRIDIUM_9604 myModule;

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// We need to tell the library what GPIO pin is connected to the Iridium 9604 power pin.
// Change the pin number if required.
//SFE_IRIDIUM_9604 myModule(34);

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// If you have access to the Iridium 9604's RESET_N pin, you can pass that to the library too
// allowing it to do an emergency shutdown if required.
// Change the pin numbers if required.
//SFE_IRIDIUM_9604 myModule(34, 35); // PWR_ON, RESET_N

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

// printf to Serial. (Use \r\n for a new line: terminals such as Tera Term need the \r)
void myPrintf(const char *format, ...)
{
  char buf[256];
  va_list args;
  va_start(args, format);
  vsnprintf(buf, sizeof(buf), format, args);
  va_end(args);
  Serial.print(buf);
}

// Stop here forever
void freeze(const char *message)
{
  if (message != nullptr)
    Serial.println(message);
  while (1)
    ; // Do nothing more
}

const bool useAssistNow = true; // Set this to false to see how long the first fix takes without AssistNow
const bool coldStart = true;    // Cold-start the GNSS with UBX-CFG-RST, so the TTFF shows the effect of AssistNow. (See the note below)
const bool downloadFile = true; // Set this to false to use the Predictive Orbits file already stored in the module

// The GNSS systems to use: GPS, SBAS, Galileo, QZSS and GLONASS - the systems covered by AssistNow Predictive Orbits
// (GPS, Galileo and GLONASS). Cast the sum.
// The M10 can track up to four major GNSS at once, but (firmware SPG 5.10) GLONASS L1OF and BeiDou B1I can not be used
// together. If the combination is not supported, the module selects its own: check with AT+UGPS? or gpsGetState()
const IRIDIUM_9604_gnss_system_t gnssSystems = (IRIDIUM_9604_gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_SBAS | GNSS_SYSTEM_GALILEO | GNSS_SYSTEM_QZSS | GNSS_SYSTEM_GLONASS);

// Thingstream Zero Touch Provisioning (ZTP) for AssistNow
static const char ztpServer[] = "api.thingstream.io";
static const char ztpPath[] = "/ztp/assistnow/credentials";

// The AssistNow Predictive Orbits request: predicted orbits for the next 3 days (one set of UBX-MGA-ANO messages per day)
// and the almanac, for GPS, Galileo and GLONASS. Commas are URL-encoded as %2C.
// uporb_1, uporb_3, uporb_7 and uporb_14 are 1, 3, 7 and 14 days. More days means a larger file: up to ~135 KB.
// (This example reads the whole file into RAM. Use getFileBlock to read a large file in parts)
static const char predictiveOrbitsData[] = "uporb_3%2Cualm";
static const char predictiveOrbitsGNSS[] = "gps%2Cgal%2Cglo";

// The files in the module's file system
static const char ztpRequestFile[] = "ztp_request.json";
static const char ztpResponseFile[] = "ztp_response.json";
static const char assistNowFile[] = "assistnow_predictive.ubx"; // Kept in the module file system, for use on later days

static const int httpProfile = 0;     // The HTTP profile
static const int securityProfile = 0; // The security (TLS) profile

// ---------------------------------------------------------------------------------------------
// UBX helpers

static const uint8_t UBX_CLASS_NAV = 0x01;
static const uint8_t UBX_NAV_STATUS = 0x03;
static const uint8_t UBX_NAV_ORB = 0x34;
static const uint8_t UBX_CLASS_CFG = 0x06;
static const uint8_t UBX_CFG_RST = 0x04;
static const uint8_t UBX_CLASS_MON = 0x0A;
static const uint8_t UBX_MON_VER = 0x04;
static const uint8_t UBX_CLASS_SEC = 0x27;
static const uint8_t UBX_CLASS_MGA = 0x13;
static const uint8_t UBX_MGA_ANO = 0x20;
static const uint8_t UBX_MGA_INI = 0x40;
static const uint8_t UBX_SEC_UNIQID = 0x03;

// Convert bytes to a hex string. hex must be at least (len * 2) + 1 characters
static void bytesToHex(const uint8_t *bytes, size_t len, char *hex, bool upperCase)
{
  const char *digits = upperCase ? "0123456789ABCDEF" : "0123456789abcdef";
  for (size_t i = 0; i < len; i++)
  {
    hex[i * 2] = digits[bytes[i] >> 4];
    hex[(i * 2) + 1] = digits[bytes[i] & 0x0F];
  }
  hex[len * 2] = '\0';
}

// Check for a complete, valid UBX message at the start of buf. Returns its length, or 0 if invalid / incomplete
static size_t validUBXmessage(const uint8_t *buf, size_t len)
{
  if ((len < 8) || (buf[0] != 0xB5) || (buf[1] != 0x62))
    return 0;
  size_t msgLen = ((size_t)buf[4] | ((size_t)buf[5] << 8)) + 8;
  if (len < msgLen)
    return 0;
  uint8_t ckA = 0, ckB = 0;
  for (size_t i = 2; i < (msgLen - 2); i++)
  {
    ckA += buf[i];
    ckB += ckA;
  }
  if ((ckA != buf[msgLen - 2]) || (ckB != buf[msgLen - 1]))
    return 0;
  return msgLen;
}

// Poll a UBX message (no payload). Returns the length of the complete response message, or 0 on error
static size_t pollUBX(uint8_t msgClass, uint8_t msgId, uint8_t *response, size_t responseSize)
{
  size_t responseLen = 0;
  if (myModule.sendUBXmessage(msgClass, msgId, nullptr, 0, response, responseSize, &responseLen) != IRIDIUM_9604_SUCCESS)
    return 0;
  size_t msgLen = validUBXmessage(response, responseLen);
  if ((msgLen == 0) || (response[2] != msgClass) || (response[3] != msgId))
    return 0;
  return msgLen;
}

// ---------------------------------------------------------------------------------------------
// HTTP helpers

static volatile bool httpResultSeen = false;
static volatile int httpResult = 0;

// processHTTPcommandResult is called when the +UUHTTPCR URC arrives
static void processHTTPcommandResult(int profile, int command, int result)
{
  httpResult = result;
  httpResultSeen = true;
}

// Configure the security and HTTP profiles for HTTPS to server
static bool configureHTTPS(const char *server)
{
  // Security profile: TLS, with the Server Name Indication set to the server name.
  // Note: this example does not validate the server's certificate. For production, import the server's root CA
  // certificate (AT+USECMNG) and set the validation level (IRIDIUM_9604_SEC_PROFILE_PARAM_CERT_VAL_LEVEL) to validate it
  myModule.resetSecurityProfile(securityProfile);
  if (myModule.configSecurityProfile(securityProfile, IRIDIUM_9604_SEC_PROFILE_PARAM_CERT_VAL_LEVEL, IRIDIUM_9604_SEC_PROFILE_CERTVAL_OPCODE_NO) != IRIDIUM_9604_SUCCESS)
    return false;
  if (myModule.configSecurityProfile(securityProfile, IRIDIUM_9604_SEC_PROFILE_PARAM_TLS_VER, IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_VER1_2) != IRIDIUM_9604_SUCCESS)
    return false;
  if (myModule.configSecurityProfileString(securityProfile, IRIDIUM_9604_SEC_PROFILE_PARAM_SNI, server) != IRIDIUM_9604_SUCCESS)
    return false;

  // HTTP profile: the server name and HTTPS (port 443) using the security profile
  myModule.resetHTTPprofile(httpProfile);
  if (myModule.setHTTPserverName(httpProfile, server) != IRIDIUM_9604_SUCCESS)
    return false;
  if (myModule.setHTTPsecure(httpProfile, true, securityProfile) != IRIDIUM_9604_SUCCESS)
    return false;
  myModule.setHTTPCommandCallback(&processHTTPcommandResult);
  return true;
}

// Wait for the +UUHTTPCR URC. Returns true if the HTTP request succeeded
static bool waitForHTTPResult(unsigned long timeout)
{
  myPrintf("Waiting for the HTTP result");
  unsigned long start = millis();
  unsigned long lastDot = start;
  while ((!httpResultSeen) && ((millis() - start) < timeout))
  {
    myModule.bufferedPoll(); // Process the URCs
    delay(10);
    if ((millis() - lastDot) >= 1000)
    {
      lastDot = millis();
      myPrintf(".");
    }
  }
  myPrintf("\r\n");
  if (!httpResultSeen)
  {
    myPrintf("No HTTP result!\r\n");
    return false;
  }
  if (httpResult != 1)
  {
    int errorClass = 0, errorCode = 0;
    myModule.getHTTPprotocolError(httpProfile, &errorClass, &errorCode);
    myPrintf("The HTTP request failed! Error class: %d  code: %d\r\n", errorClass, errorCode);
    return false;
  }
  return true;
}

// Read an HTTP response file. The file contains the HTTP status line and headers, then the body.
// Returns the file contents (malloc'd - free it), the status code and the body. Returns nullptr on error
static uint8_t *readHTTPresponse(const char *filename, int *status, uint8_t **body, size_t *bodyLen)
{
  int fileSize = 0;
  if ((myModule.getFileSize(filename, &fileSize) != IRIDIUM_9604_SUCCESS) || (fileSize <= 0))
  {
    myPrintf("Could not read the size of %s\r\n", filename);
    return nullptr;
  }
  uint8_t *contents = (uint8_t *)calloc(fileSize + 1, 1); // + 1 for a NULL - so the body can be treated as text
  if (contents == nullptr)
  {
    myPrintf("Could not allocate %d bytes\r\n", fileSize);
    return nullptr;
  }
  if (myModule.getFileContents(filename, (char *)contents) != IRIDIUM_9604_SUCCESS)
  {
    myPrintf("Could not read %s\r\n", filename);
    free(contents);
    return nullptr;
  }
  *status = 0;
  *body = contents;
  *bodyLen = fileSize;
  if (memcmp(contents, "HTTP/", 5) == 0) // Status line: "HTTP/1.1 200 OK"
  {
    const char *space = strchr((const char *)contents, ' ');
    if (space != nullptr)
      *status = atoi(space + 1);
    // The body starts after the first blank line
    for (int i = 0; i < (fileSize - 3); i++)
    {
      if (memcmp(&contents[i], "\r\n\r\n", 4) == 0)
      {
        *body = &contents[i + 4];
        *bodyLen = fileSize - (i + 4);
        break;
      }
    }
  }
  return contents;
}

// Find "key":"value" in JSON text and copy the value. Returns false if not found
static bool jsonGetString(const char *json, const char *key, char *value, size_t valueSize)
{
  char pattern[64];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);
  const char *p = strstr(json, pattern);
  if (p == nullptr)
    return false;
  p += strlen(pattern);
  while ((*p == ' ') || (*p == ':'))
    p++;
  if (*p != '\"')
    return false;
  p++;
  size_t i = 0;
  while ((*p != '\"') && (*p != '\0') && (i < (valueSize - 1)))
  {
    if ((*p == '\\') && (*(p + 1) != '\0')) // Skip the escape character (e.g. \/)
      p++;
    value[i++] = *p++;
  }
  value[i] = '\0';
  return (*p == '\"');
}

// URL-encode text: everything except A-Z a-z 0-9 - _ . ~ is encoded as %XX
static void urlEncode(const char *text, char *encoded, size_t encodedSize)
{
  size_t i = 0;
  for (; (*text != '\0') && (i < (encodedSize - 4)); text++)
  {
    if (isalnum((unsigned char)*text) || (*text == '-') || (*text == '_') || (*text == '.') || (*text == '~'))
      encoded[i++] = *text;
    else
      i += sprintf(&encoded[i], "%%%02X", (unsigned char)*text);
  }
  encoded[i] = '\0';
}

// ---------------------------------------------------------------------------------------------
// NTP

#include <time.h>

// getNTPTime is in Iridium_9604_NTP.ino

// ---------------------------------------------------------------------------------------------
// AssistNow helpers

static uint8_t uniqid[64];   // The UBX-SEC-UNIQID message
static size_t uniqidLen = 0;
static uint8_t monver[512];  // The UBX-MON-VER message
static size_t monverLen = 0;

// Zero Touch Provisioning: send the device profile token, UBX-SEC-UNIQID and UBX-MON-VER to Thingstream.
// Thingstream returns the chipcode (the credentials for this GNSS) and the AssistNow service URL
static bool getChipcode(char *chipcode, size_t chipcodeSize, char *serviceUrl, size_t serviceUrlSize)
{
  // Build the JSON request:
  // {"token":"<token>","messages":{"UBX-SEC-UNIQID":"<hex>","UBX-MON-VER":"<hex>"}}
  size_t jsonSize = strlen(myZTPToken) + (uniqidLen * 2) + (monverLen * 2) + 128;
  char *json = (char *)calloc(jsonSize, 1);
  if (json == nullptr)
    return false;
  int len = snprintf(json, jsonSize, "{\"token\":\"%s\",\"messages\":{\"UBX-SEC-UNIQID\":\"", myZTPToken);
  bytesToHex(uniqid, uniqidLen, &json[len], false);
  len += uniqidLen * 2;
  len += snprintf(&json[len], jsonSize - len, "\",\"UBX-MON-VER\":\"");
  bytesToHex(monver, monverLen, &json[len], false);
  len += monverLen * 2;
  len += snprintf(&json[len], jsonSize - len, "\"}}");

  // The module can only POST JSON from a file. Write the request to a file
  myModule.deleteFile(ztpRequestFile); // Delete any old file. (This fails if the file does not exist)
  IRIDIUM_9604_error_t err = myModule.appendFileContents(ztpRequestFile, json, len);
  free(json); // The request contains the token. Don't keep it in RAM
  if (err != IRIDIUM_9604_SUCCESS)
  {
    myPrintf("Could not write %s\r\n", ztpRequestFile);
    return false;
  }

  if (!configureHTTPS(ztpServer))
  {
    myPrintf("Could not configure HTTPS!\r\n");
    return false;
  }

  myPrintf("Sending the ZTP request to https://%s%s\r\n", ztpServer, ztpPath);
  httpResultSeen = false;
  err = myModule.sendHTTPPOSTfile(httpProfile, ztpPath, ztpResponseFile, ztpRequestFile, IRIDIUM_9604_HTTP_CONTENT_APPLICATION_JSON);
  bool success = (err == IRIDIUM_9604_SUCCESS) && waitForHTTPResult(60000);
  myModule.deleteFile(ztpRequestFile); // The request contains the token. Delete it
  if (!success)
    return false;

  int status = 0;
  uint8_t *body = nullptr;
  size_t bodyLen = 0;
  uint8_t *contents = readHTTPresponse(ztpResponseFile, &status, &body, &bodyLen);
  if (contents == nullptr)
    return false;
  myModule.deleteFile(ztpResponseFile); // The response contains the chipcode. Delete it

  if ((status != 0) && (status != 200)) // status is 0 if the file has no HTTP status line
  {
    myPrintf("The ZTP request failed! HTTP status: %d\r\n%s\r\n", status, (const char *)body);
    free(contents);
    return false;
  }

  // Response: {"chipcode":"...","serviceUrl":"https://...","allowedData":...}
  bool found = jsonGetString((const char *)body, "chipcode", chipcode, chipcodeSize) &&
        jsonGetString((const char *)body, "serviceUrl", serviceUrl, serviceUrlSize);
  if (found)
  {
    myPrintf("Received the chipcode\r\n"); // For security, the chipcode is not printed
    const char *allowed = strstr((const char *)body, "\"allowedData\"");
    if (allowed != nullptr)
    {
      myPrintf("Allowed data: ");
      for (const char *p = allowed + 13; (*p != '\0') && (*p != '}'); p++)
        if ((*p != ':') && (*p != ' '))
          Serial.write(*p);
      myPrintf("\r\n");
    }
  }
  else
    myPrintf("The ZTP response does not contain the chipcode and the service URL!\r\n");
  free(contents);
  return found;
}

// Download the AssistNow Predictive Orbits data into a file
static bool getPredictiveOrbits(const char *chipcode, const char *serviceUrl)
{
  // Split the service URL into the server and path
  const char *server = serviceUrl;
  if (strncmp(server, "https://", 8) == 0)
    server += 8;
  else if (strncmp(server, "http://", 7) == 0)
    server += 7;
  const char *path = strchr(server, '/');
  char serverName[128];
  size_t serverLen = (path != nullptr) ? (size_t)(path - server) : strlen(server);
  if (serverLen >= sizeof(serverName))
    return false;
  memcpy(serverName, server, serverLen);
  serverName[serverLen] = '\0';
  if (path == nullptr)
    path = "/";

  char encodedChipcode[256];
  urlEncode(chipcode, encodedChipcode, sizeof(encodedChipcode));
  char request[512];
  snprintf(request, sizeof(request), "%s%cchipcode=%s&data=%s&gnss=%s", path, strchr(path, '?') ? '&' : '?',
      encodedChipcode, predictiveOrbitsData, predictiveOrbitsGNSS);

  if (!configureHTTPS(serverName))
  {
    myPrintf("Could not configure HTTPS!\r\n");
    return false;
  }

  myPrintf("Requesting the AssistNow Predictive Orbits data from https://%s%s\r\n", serverName, path); // The chipcode is not printed
  httpResultSeen = false;
  IRIDIUM_9604_error_t err = myModule.sendHTTPGET(httpProfile, request, assistNowFile);
  return (err == IRIDIUM_9604_SUCCESS) && waitForHTTPResult(60000);
}

// Days since 1970-01-01 for a date in the Gregorian calendar (y is the full year)
static long daysFromCivil(int y, unsigned mo, unsigned d)
{
  y -= (mo <= 2) ? 1 : 0;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}

// Read the module clock and convert it to UTC. (The clock may hold local time: e.g. after a network time zone update)
static bool readClockUTC(struct tm *utc)
{
  uint8_t y, mo, d, h, min, s;
  int8_t tz;
  if (myModule.clock(&y, &mo, &d, &h, &min, &s, &tz) != IRIDIUM_9604_SUCCESS)
    return false;
  time_t t = (time_t)daysFromCivil(2000 + y, mo, d) * 86400 + (h * 3600) + (min * 60) + s;
  t -= (time_t)tz * 15 * 60; // tz is in quarters of an hour
  gmtime_r(&t, utc);
  return true;
}

// Send the time to the GNSS: UBX-MGA-INI-TIME_UTC. AssistNow Offline / Predictive Orbits data needs the time
static void sendTime(const struct tm *utc)
{
  uint8_t payload[24] = {0};
  payload[0] = 0x10;                          // type: TIME_UTC
  payload[3] = 0x80;                          // leapSecs: -128 = unknown
  uint16_t year = utc->tm_year + 1900;
  payload[4] = year & 0xFF;
  payload[5] = year >> 8;
  payload[6] = utc->tm_mon + 1;
  payload[7] = utc->tm_mday;
  payload[8] = utc->tm_hour;
  payload[9] = utc->tm_min;
  payload[10] = utc->tm_sec;
  payload[16] = 2;                            // tAccS: the clock is set from NTP, to the nearest second. Allow 2 seconds
  if (myModule.sendUBXmessage(UBX_CLASS_MGA, UBX_MGA_INI, payload, sizeof(payload)) != IRIDIUM_9604_SUCCESS)
    myPrintf("Warning: could not send UBX-MGA-INI-TIME_UTC\r\n");
}

// Send the AssistNow data (UBX-MGA messages) to the GNSS, one message at a time.
// The UBX-MGA-ANO (Predictive Orbits) messages are only sent for today's date (y = years since 2000): the integration
// manual says to send only the messages whose timestamp is closest to the current date. All other messages (the almanac) are sent.
// Note: +UGUBX returns "no message" for each one. The GNSS's UBX-MGA-ACK messages are not passed back by the module,
// so the result is checked with UBX-NAV-ORB instead (see printOrbitDatabase)
static void pushAssistNowData(const uint8_t *data, size_t dataLen, uint8_t y, uint8_t mo, uint8_t d)
{
  size_t numMessages = 0, numFailed = 0, numSkipped = 0;
  unsigned long start = millis();

  size_t offset = 0;
  while (offset < dataLen)
  {
    size_t msgLen = validUBXmessage(&data[offset], dataLen - offset);
    if (msgLen == 0)
    {
      offset++; // Not a valid message. Look for the next one
      continue;
    }
    const uint8_t *msg = &data[offset];
    // UBX-MGA-ANO payload: type, version, svId, gnssId, year (since 2000), month, day, ...
    if ((msg[2] == UBX_CLASS_MGA) && (msg[3] == UBX_MGA_ANO) && (msgLen >= 13) &&
      ((msg[6 + 4] != y) || (msg[6 + 5] != mo) || (msg[6 + 6] != d)))
    {
      numSkipped++; // Not today's
      offset += msgLen;
      continue;
    }
    char *hex = (char *)malloc((msgLen * 2) + 1);
    if (hex == nullptr)
      break;
    bytesToHex(msg, msgLen, hex, true);
    if (myModule.sendUBX(hex) != IRIDIUM_9604_SUCCESS)
      numFailed++;
    free(hex);
    numMessages++;
    if ((numMessages % 25) == 0)
    {
      myPrintf("  %u messages sent\r\n", (unsigned)numMessages);
    }
    offset += msgLen;
  }
  unsigned long ms = millis() - start;
  myPrintf("Sent %u MGA messages in %lu.%lu seconds (%u failed). Skipped %u UBX-MGA-ANO messages for other days\r\n", (unsigned)numMessages,
      ms / 1000, (ms % 1000) / 100, (unsigned)numFailed, (unsigned)numSkipped);
}

// Poll UBX-NAV-ORB and print, for each GNSS, how many satellites have usable ephemeris and almanac data - and how many
// of those came from AssistNow (external aiding) - and how many have usable AssistNow Offline / Predictive Orbits data
static void printOrbitDatabase(void)
{
  static uint8_t navOrb[1024];
  size_t len = pollUBX(UBX_CLASS_NAV, UBX_NAV_ORB, navOrb, sizeof(navOrb));
  if (len < 16)
  {
    myPrintf("Could not poll UBX-NAV-ORB\r\n");
    return;
  }
  const uint8_t *payload = &navOrb[6];
  uint8_t numSv = payload[5];
  const char *gnssNames[] = {"GPS", "SBAS", "Galileo", "BeiDou", "IMES", "QZSS", "GLONASS", "NavIC"};
  unsigned eph[8] = {0}, ephAided[8] = {0}, alm[8] = {0}, almAided[8] = {0}, predicted[8] = {0};
  for (uint8_t i = 0; (i < numSv) && ((size_t)(8 + (i * 6) + 6) <= (len - 8)); i++)
  {
    const uint8_t *sv = &payload[8 + (i * 6)];
    uint8_t gnssId = sv[0];
    if (gnssId > 7)
      continue;
    uint8_t ephUsability = sv[3] & 0x1F, ephSource = sv[3] >> 5; // Usability: 0 = not usable, 31 = unknown
    uint8_t almUsability = sv[4] & 0x1F, almSource = sv[4] >> 5;  // Source: 1 = GNSS transmission, 2 = external aiding
    if ((ephUsability > 0) && (ephUsability < 31))
    {
      eph[gnssId]++;
      if (ephSource == 2)
        ephAided[gnssId]++;
    }
    if ((almUsability > 0) && (almUsability < 31))
    {
      alm[gnssId]++;
      if (almSource == 2)
        almAided[gnssId]++;
    }
    uint8_t orbUsability = sv[5] & 0x1F, orbType = sv[5] >> 5; // Type: 1 = AssistNow Offline (Predictive Orbits), 2 = Autonomous
    if ((orbType == 1) && (orbUsability > 0) && (orbUsability < 31))
      predicted[gnssId]++;
  }
  myPrintf("Orbit database (UBX-NAV-ORB): satellites with usable data (from AssistNow)\r\n");
  bool none = true;
  for (int g = 0; g < 8; g++)
  {
    if ((eph[g] > 0) || (alm[g] > 0) || (predicted[g] > 0))
    {
      myPrintf("  %-8s ephemeris: %2u (%2u)  almanac: %2u (%2u)  predicted orbits: %2u\r\n", gnssNames[g], eph[g], ephAided[g],
         alm[g], almAided[g], predicted[g]);
      none = false;
    }
  }
  if (none)
    myPrintf("  (none)\r\n");
}

// ---------------------------------------------------------------------------------------------

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

void setup()
{
  String currentOperator = "";

  Serial.begin(115200); // Start the serial console

  // On ESP32, if you need non-default serial pins, uncomment and adapt the next three lines:
  //int rxPin = 16;
  //int txPin = 17;
  //moduleSerial.begin(115200, SERIAL_8N1, rxPin, txPin);

  // Wait for user to press key to begin
  Serial.println(F("Iridium 9604 Example"));
  Serial.println(F("Press any key to begin"));

  while (!Serial.available()) // Wait for the user to press a key (send any serial character)
    ;
  while (Serial.available()) // Empty the serial RX buffer
    Serial.read();

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  //myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on Serial

  if (useAssistNow && (strlen(myZTPToken) == 0))
    freeze("Please add your ZTP token to secrets.h. Freezing...");

  // Initialize the Iridium 9604
  if (myModule.begin(moduleSerial, 115200) )
  {
    Serial.println(F("Iridium 9604 connected!"));
  }
  else
  {
    Serial.println(F("Unable to communicate with the Iridium 9604."));
    Serial.println(F("Manually power-on the Iridium 9604 and try again."));
    while (1) ; // Loop forever on fail
  }

  // The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only one at a time.
  // This example needs LTE Cat M1. setRAT does nothing if LTE Cat M1 is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds.)
  if (myModule.setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the LTE Cat M1 radio access technology! Freezing..."));
    while (1)
      ; // Do nothing more
  }
  Serial.println();

  // First check to see if we're connected to an operator:
  if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Connected to: "));
    Serial.println(currentOperator);
  }
  else
  {
    Serial.print(F("The Iridium 9604 is not yet connected to an operator. Please use the previous examples to connect. Or wait and retry. Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // The Iridium 9604 does not support the SARA-R5's AT+UPSD / AT+UPSDA data profiles. Its internal TCP/IP stack uses
  // the PDP (Packet Data Protocol) context set by AT+UDCONF=19 (cid 1 - the default EPS bearer), which the network
  // activates during the LTE attach. Check that PDP context is active - and activate it if it is not
  int pdpCid = 1;
  if (myModule.getDefaultPDPcontext(&pdpCid) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: getDefaultPDPcontext failed. Assuming PDP context 1"));
  bool pdpActive = false;
  if ((myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS) || !pdpActive)
  {
    Serial.print(F("Activating PDP context "));
    Serial.println(pdpCid);
    if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("activatePDPcontext failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }

  // Turn the GNSS on, with no aiding: this example provides the aiding data itself.
  // gpsSetAiding does nothing if the GNSS is already on with the same aiding mode and systems
  if (myModule.gpsSetAiding(GNSS_AIDING_MODE_NONE, gnssSystems) != IRIDIUM_9604_SUCCESS)
    freeze("gpsSetAiding failed! Freezing...");

  // Disable the NMEA messages. (A previous example may have left them enabled.) NMEA URCs arriving during the
  // file reads would only slow things down. This example uses UBX-NAV-STATUS instead
  if (myModule.disableAllNMEA() != IRIDIUM_9604_SUCCESS)
    myPrintf("Warning: disableAllNMEA failed!\r\n");

  // ZTP and the AssistNow data request
  uint8_t *assistNowContents = nullptr; // The AssistNow file contents
  uint8_t *assistNowData = nullptr;     // The MGA messages (after the HTTP header)
  size_t assistNowDataLen = 0;
  bool download = downloadFile;
  if (useAssistNow)
  {
    // Get the time from an NTP server and use it to set the module clock (UTC). The GNSS needs the time to use the
    // Predictive Orbits data - and only today's UBX-MGA-ANO messages are sent to it
    // NTP uses UDP: a request or its reply can be lost. So try up to three times
    uint8_t y, mo, d, h, min, s;
    bool gotTime = false;
    for (int attempt = 1; (attempt <= 3) && !gotTime; attempt++)
    {
      gotTime = getNTPTime(&y, &mo, &d, &h, &min, &s);
      if (!gotTime && (attempt < 3))
        myPrintf("Retrying NTP...\r\n");
    }
    if (gotTime)
    {
      if (myModule.setClock(y, mo, d, h, min, s, 0) != IRIDIUM_9604_SUCCESS)
        freeze("setClock failed! Freezing...");
    }
    else
    {
      // No NTP. The network may have set the module clock (NITZ). Use it if it looks valid.
      // (The factory default is 15/01/01: a clock still in 2015 has not been set)
      struct tm utc;
      if ((!readClockUTC(&utc)) || (utc.tm_year < 125))
        freeze("NTP failed and the module clock has not been set! Freezing...");
      myPrintf("NTP failed. Using the module clock\r\n");
    }
    myPrintf("The module clock is: %s\r\n", myModule.clock().c_str());

    int fileSize = 0;
    if ((!download) && ((myModule.getFileSize(assistNowFile, &fileSize) != IRIDIUM_9604_SUCCESS) || (fileSize <= 0)))
    {
      myPrintf("%s not found. Downloading it\r\n", assistNowFile);
      download = true;
    }
  }
  if (useAssistNow && download)
  {
    // Poll UBX-SEC-UNIQID and UBX-MON-VER. ZTP needs both. (For privacy, the unique ID is not printed)
    uniqidLen = pollUBX(UBX_CLASS_SEC, UBX_SEC_UNIQID, uniqid, sizeof(uniqid));
    monverLen = pollUBX(UBX_CLASS_MON, UBX_MON_VER, monver, sizeof(monver));
    if ((uniqidLen == 0) || (monverLen == 0))
      freeze("Could not poll UBX-SEC-UNIQID and UBX-MON-VER! Freezing...");
    myPrintf("GNSS: %s\r\n", (const char *)&monver[6]); // The software version (NULL-terminated)

    // Get the chipcode. This example runs ZTP every time it downloads the data. The chipcode is unique to this GNSS
    // and does not change: it is beneficial to save it - securely, e.g. in encrypted NVS - and only repeat ZTP if the
    // AssistNow data request fails. (See the note at the top of this file)
    static char chipcode[256];
    static char serviceUrl[256];
    if (!getChipcode(chipcode, sizeof(chipcode), serviceUrl, sizeof(serviceUrl)))
      freeze("ZTP failed! Freezing...");

    if (!getPredictiveOrbits(chipcode, serviceUrl))
      freeze("The AssistNow Predictive Orbits request failed! Freezing...");
    memset(chipcode, 0, sizeof(chipcode)); // Clear the chipcode from RAM
  }
  if (useAssistNow)
  {
    // Read the Predictive Orbits file. (It stays in the module file system: set downloadFile to false to use it again)
    int status = 0;
    assistNowContents = readHTTPresponse(assistNowFile, &status, &assistNowData, &assistNowDataLen);
    if (assistNowContents == nullptr)
      freeze("Could not read the AssistNow data! Freezing...");
    if ((status != 0) && (status != 200)) // status is 0 if the file has no HTTP status line
    {
      myPrintf("The AssistNow request failed! HTTP status: %d\r\n%s\r\n", status, (const char *)assistNowData);
      freeze("Freezing...");
    }
    myPrintf("Read %u bytes of AssistNow data\r\n", (unsigned)assistNowDataLen);
  }

  // Restart the GNSS, so we can measure the Time To First Fix: power it off and on again
  myPrintf("Restarting the GNSS\r\n");
  myModule.gpsPower(false);
  delay(1000);
  if (myModule.gpsSetAiding(GNSS_AIDING_MODE_NONE, gnssSystems) != IRIDIUM_9604_SUCCESS)
    freeze("gpsSetAiding failed! Freezing...");

  if (coldStart)
  {
    // Cold-start the GNSS: send UBX-CFG-RST (class 0x06, ID 0x04) with AT+UGUBX
    // navBbrMask 0xFFFF: clear the ephemeris, almanac, position, time etc.; resetMode 0x02: controlled software reset (GNSS only)
    // Without this, restarting the GNSS (AT+UGPS=0 then AT+UGPS=1) is a hot start: the GNSS keeps its orbit database,
    // so the TTFF is ~1 second with or without AssistNow.
    // Note: the Iridium 9604 AT commands manual recommends not resetting the GNSS with UBX messages while it is in use,
    // as the GNSS configuration may then not match the module's. (This has worked well in testing)
    const uint8_t cfgRst[] = {0xFF, 0xFF, 0x02, 0x00};
    myPrintf("Cold-starting the GNSS\r\n");
    if (myModule.sendUBXmessage(UBX_CLASS_CFG, UBX_CFG_RST, cfgRst, sizeof(cfgRst)) != IRIDIUM_9604_SUCCESS)
      myPrintf("Warning: the cold start (UBX-CFG-RST) failed!\r\n");
  }

  // Wait until the GNSS responds
  bool ready = false;
  for (int i = 0; (i < 10) && !ready; i++)
  {
    delay(500);
    ready = (pollUBX(UBX_CLASS_SEC, UBX_SEC_UNIQID, uniqid, sizeof(uniqid)) > 0);
  }
  if (!ready)
    freeze("The GNSS is not responding! Freezing...");

  if (useAssistNow)
  {
    // Send the time first, then the almanac and today's Predictive Orbits
    struct tm utc;
    if (readClockUTC(&utc))
    {
      sendTime(&utc);
      myPrintf("Sending the AssistNow data for %04d-%02d-%02d to the GNSS\r\n", utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday);
      pushAssistNowData(assistNowData, assistNowDataLen, utc.tm_year - 100, utc.tm_mon + 1, utc.tm_mday);
    }
    else
      myPrintf("Could not read the clock! The AssistNow data was not sent\r\n");
    free(assistNowContents);
  }

  // Check what the GNSS knows
  printOrbitDatabase();

  // Poll UBX-NAV-STATUS once per second. Its ttff field is the Time To First Fix (ms) since the GNSS started.
  // For privacy, the position is not printed
  myPrintf("Waiting for the first fix...\r\n");
  const char *fixTypes[] = {"No fix", "Dead reckoning", "2D", "3D", "GNSS + dead reckoning", "Time only"};
  unsigned long start = millis();
  uint8_t navStatus[64];
  while ((millis() - start) < 120000)
  {
    unsigned long loopStart = millis();
    myModule.bufferedPoll(); // Process any URCs
    if (pollUBX(UBX_CLASS_NAV, UBX_NAV_STATUS, navStatus, sizeof(navStatus)) > 0)
    {
      const uint8_t *payload = &navStatus[6];
      uint8_t gpsFix = payload[4];
      uint32_t ttff = (uint32_t)payload[8] | ((uint32_t)payload[9] << 8) | ((uint32_t)payload[10] << 16) | ((uint32_t)payload[11] << 24);
      uint32_t msss = (uint32_t)payload[12] | ((uint32_t)payload[13] << 8) | ((uint32_t)payload[14] << 16) | ((uint32_t)payload[15] << 24);
      myPrintf("Time since GNSS start: %lu.%lus  Fix: %s\r\n", (unsigned long)(msss / 1000), (unsigned long)((msss % 1000) / 100), gpsFix <= 5 ? fixTypes[gpsFix] : "?");
      if (ttff > 0)
      {
        myPrintf("\r\nTime To First Fix: %lu.%lu seconds (%s)\r\n", (unsigned long)(ttff / 1000), (unsigned long)((ttff % 1000) / 100), useAssistNow ? "with AssistNow Predictive Orbits" : "without AssistNow");
        break;
      }
    }
    else
      myPrintf("Could not poll UBX-NAV-STATUS\r\n");
    unsigned long elapsed = millis() - loopStart; // Poll once per second. (The poll itself takes a while)
    if (elapsed < 1000)
      delay(1000 - elapsed);
  }
  if ((millis() - start) >= 120000)
    myPrintf("No fix after 120 seconds. Check the antenna and the view of the sky\r\n");

  myPrintf("\r\nDone\r\n");
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

void loop()
{
  // Nothing to do here
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
