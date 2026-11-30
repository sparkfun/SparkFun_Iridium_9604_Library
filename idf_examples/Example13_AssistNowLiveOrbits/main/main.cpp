/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * u-blox AssistNow Live Orbits, with Thingstream Zero Touch Provisioning (ZTP) - using the Iridium 9604's internal GNSS
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: January 8th 2021
 * Rewritten for ZTP and Live Orbits by Claude, directed by Paul Clark
 *
 * ESP-IDF version of the Arduino example Example13_AssistNowLiveOrbits.ino
 *
 * The legacy u-blox AssistNow Online and Offline services (token-based) reached End of Maintenance and End of
 * Support on May 31st 2026. They are replaced by AssistNow Live Orbits and Predictive Orbits. These need a
 * "chipcode": credentials which are unique to each GNSS receiver. The chipcode is obtained by Zero Touch
 * Provisioning (ZTP), using the token of a Thingstream AssistNow Device Profile.
 *
 * This example is based on the u-blox assistnow_example.py (v1.1.1). It:
 *   * Polls UBX-SEC-UNIQID and UBX-MON-VER from the Iridium 9604's u-blox M10 GNSS (AT+UGUBX)
 *   * Sends them, with your ZTP token, to Thingstream (HTTPS POST: AT+UHTTPC). Thingstream returns the chipcode and the
 *     AssistNow service URL
 *   * Requests the AssistNow Live Orbits data (HTTPS GET). The data is stored in the module's file system
 *   * Restarts the GNSS and sends the AssistNow data (UBX-MGA messages) to it (AT+UGUBX)
 *   * Polls UBX-NAV-ORB and prints how many satellites have ephemeris and almanac data (and how many from AssistNow)
 *   * Polls UBX-NAV-STATUS and prints the Time To First Fix (TTFF)
 *
 * Set useAssistNow to false to see how long the first fix takes without AssistNow.
 *
 * Live Orbits is a premium service. A Developer device can make 300 requests per month.
 * For privacy and security, this example does not print the position, the GNSS unique ID, the token or the chipcode.
 * (But the debug output - enableDebugging() - does include the GNSS unique ID and the chipcode.)
 *
 * The chipcode: this example runs ZTP every time, which is allowed. But the chipcode does not change: it is unique to
 * this GNSS. Saving it - and repeating ZTP only if the AssistNow data request fails - saves ~6 seconds and a request.
 * The chipcode is a credential: save it securely, e.g. in encrypted NVS on the ESP32 (nvs_flash with NVS encryption;
 * Preferences on Arduino-ESP32). Do not save it in plain text, e.g. in the module's file system.
 * Note: this example does not validate the servers' certificates. For production, import the root CA certificate
 * (AT+USECMNG) and enable certificate validation in the security profile.
 *
 * Set your ZTP token with: idf.py menuconfig -> "Example Configuration"
 * This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect: ESP32 TX to Iridium 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
 * Set the UART port, baud rate, GPIO pins and ZTP token with: idf.py menuconfig -> "Example Configuration"
 * Build, flash and monitor with: idf.py -p PORT flash monitor
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "driver/uart.h"

#include "SparkFun_Iridium_9604.h"

// The NMEA message types, SfeIPAddress, etc. are inside namespace SparkFun_Iridium_9604
using namespace SparkFun_Iridium_9604;

// ---------------------------------------------------------------------------------------------
// Example helpers - the same in every Iridium 9604 ESP-IDF example
// ---------------------------------------------------------------------------------------------

static const uart_port_t moduleUart = (uart_port_t)CONFIG_EXAMPLE_UART_PORT_NUM;

// Milliseconds since boot - the equivalent of Arduino millis()
[[maybe_unused]] static unsigned long millis(void)
{
    return (unsigned long)(esp_timer_get_time() / 1000ULL);
}

// The equivalent of Arduino delay()
[[maybe_unused]] static void delay(unsigned long ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms) > 0 ? pdMS_TO_TICKS(ms) : 1);
}

// Install and configure the UART connected to the Iridium 9604. Call this before myModule.begin()
static void initModuleUart(void)
{
    uart_config_t uartConfig = {};
    uartConfig.baud_rate = CONFIG_EXAMPLE_UART_BAUD_RATE;
    uartConfig.data_bits = UART_DATA_8_BITS;
    uartConfig.parity = UART_PARITY_DISABLE;
    uartConfig.stop_bits = UART_STOP_BITS_1;
    uartConfig.flow_ctrl = ((CONFIG_EXAMPLE_UART_RTS_GPIO >= 0) && (CONFIG_EXAMPLE_UART_CTS_GPIO >= 0)) ? UART_HW_FLOWCTRL_CTS_RTS : UART_HW_FLOWCTRL_DISABLE;
    uartConfig.rx_flow_ctrl_thresh = 100;
    uartConfig.source_clk = UART_SCLK_DEFAULT;
    // 4096 byte RX buffer (NMEA URCs can arrive in bursts), no TX buffer
    ESP_ERROR_CHECK(uart_driver_install(moduleUart, 4096, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(moduleUart, &uartConfig));
    ESP_ERROR_CHECK(uart_set_pin(moduleUart, CONFIG_EXAMPLE_UART_TX_GPIO, CONFIG_EXAMPLE_UART_RX_GPIO,
                                 CONFIG_EXAMPLE_UART_RTS_GPIO >= 0 ? CONFIG_EXAMPLE_UART_RTS_GPIO : UART_PIN_NO_CHANGE,
                                 CONFIG_EXAMPLE_UART_CTS_GPIO >= 0 ? CONFIG_EXAMPLE_UART_CTS_GPIO : UART_PIN_NO_CHANGE));
}

// Stop here forever
[[maybe_unused]] static void freeze(const char *message)
{
    if (message != nullptr)
        printf("%s\n", message);
    while (true)
        vTaskDelay(pdMS_TO_TICKS(1000));
}

// Read one character from the console, without blocking. Returns -1 if nothing is available
[[maybe_unused]] static int consoleRead(void)
{
    int c = fgetc(stdin);
    if (c == EOF)
    {
        clearerr(stdin); // The console is non-blocking: clear the EOF so the next read can succeed
        return -1;
    }
    return c;
}

// Discard anything waiting in the console input
[[maybe_unused]] static void consoleFlush(void)
{
    delay(50);
    while (consoleRead() >= 0)
        ;
}

// Wait for the user to press a key (send any character from the monitor)
[[maybe_unused]] static void waitForKey(const char *prompt = "Press any key to begin")
{
    printf("%s\n", prompt);
    fflush(stdout);
    while (consoleRead() < 0)
        delay(10);
    consoleFlush();
}

// Read a line from the console (blocking). Echoes the characters. Returns the line length (CR / LF not included)
[[maybe_unused]] static size_t consoleReadLine(char *buf, size_t bufLen)
{
    size_t len = 0;
    buf[0] = 0;
    while (true)
    {
        int c = consoleRead();
        if (c < 0)
        {
            delay(10);
            continue;
        }
        if ((c == '\r') || (c == '\n'))
        {
            if (len > 0)
                break;
            continue; // Ignore empty lines (and the LF of CR LF)
        }
        if (((c == '\b') || (c == 0x7F)) && (len > 0))
        {
            len--;
            printf("\b \b");
        }
        else if ((len < bufLen - 1) && isprint(c))
        {
            buf[len++] = (char)c;
            putchar(c);
        }
        fflush(stdout);
    }
    buf[len] = 0;
    printf("\n");
    consoleFlush(); // Discard the LF of CR LF
    return len;
}

// Read an integer from the console (blocking)
[[maybe_unused]] static long consoleReadInt(void)
{
    char buf[16];
    consoleReadLine(buf, sizeof(buf));
    return strtol(buf, nullptr, 10);
}

// Print binary data as HEX(character)
[[maybe_unused]] static void printHexAndText(const uint8_t *buffer, size_t length)
{
    for (size_t i = 0; i < length; ++i)
    {
        printf("%X", buffer[i]);
        if (isprint(buffer[i]))
            printf("(%c)", buffer[i]);
        printf(" ");
    }
    printf("\n");
}

// Initialize the UART and the Iridium 9604. Freezes if the module does not respond
[[maybe_unused]] static void beginModule(SFE_IRIDIUM_9604 &module)
{
    initModuleUart();
    if (module.begin(moduleUart, CONFIG_EXAMPLE_UART_BAUD_RATE))
    {
        printf("Iridium 9604 connected!\n");
    }
    else
    {
        printf("Unable to communicate with the Iridium 9604.\n");
        freeze("Manually power-on the Iridium 9604 and try again.");
    }
}

// Select the radio access technology. The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only
// one at a time. setRAT does nothing if the RAT is already selected. (If the RAT does need to be changed,
// setRAT reboots the module - which takes a few seconds.)
[[maybe_unused]] static void selectRAT(SFE_IRIDIUM_9604 &module, IRIDIUM_9604_rat_t rat)
{
    printf("Selecting the %s RAT...\n", rat == IRIDIUM_9604_RAT_SATELLITE ? "satellite" : "LTE Cat M1");
    if (module.setRAT(rat) != IRIDIUM_9604_SUCCESS)
        freeze("Unable to select the radio access technology! Freezing...");
}

// ---------------------------------------------------------------------------------------------

static SFE_IRIDIUM_9604 myModule(CONFIG_EXAMPLE_PWR_ON_GPIO);

static const bool useAssistNow = true; // Set this to false to see how long the first fix takes without AssistNow
static const bool coldStart = true;    // Cold-start the GNSS with UBX-CFG-RST, so the TTFF shows the effect of AssistNow. (See the note below)

// The GNSS systems to use: the M10 default - GPS, SBAS, Galileo, BeiDou B1I and QZSS. Cast the sum.
// The M10 can track up to four major GNSS at once, but (firmware SPG 5.10) GLONASS L1OF and BeiDou B1I can not be used
// together. If the combination is not supported, the module selects its own: check with AT+UGPS? or gpsGetState()
static const IRIDIUM_9604_gnss_system_t gnssSystems = (IRIDIUM_9604_gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_SBAS | GNSS_SYSTEM_GALILEO | GNSS_SYSTEM_BEIDOU | GNSS_SYSTEM_QZSS);

// Thingstream Zero Touch Provisioning (ZTP) for AssistNow
static const char ztpServer[] = "api.thingstream.io";
static const char ztpPath[] = "/ztp/assistnow/credentials";

// The AssistNow Live Orbits request: live orbits, ionosphere, SV health and almanac, for GPS, Galileo, BeiDou and QZSS
// (the same systems as gnssSystems). Commas are URL-encoded as %2C
static const char liveOrbitsData[] = "ulorb_l1%2Cukion%2Cusvht%2Cualm";
static const char liveOrbitsGNSS[] = "gps%2Cgal%2Cbds%2Cqzss";

// The files in the module's file system
static const char ztpRequestFile[] = "ztp_request.json";
static const char ztpResponseFile[] = "ztp_response.json";
static const char assistNowFile[] = "assistnow_live.ubx";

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
    printf("Waiting for the HTTP result");
    fflush(stdout);
    unsigned long start = millis();
    unsigned long lastDot = start;
    while ((!httpResultSeen) && ((millis() - start) < timeout))
    {
        myModule.bufferedPoll(); // Process the URCs
        delay(10);
        if ((millis() - lastDot) >= 1000)
        {
            lastDot = millis();
            printf(".");
            fflush(stdout);
        }
    }
    printf("\n");
    if (!httpResultSeen)
    {
        printf("No HTTP result!\n");
        return false;
    }
    if (httpResult != 1)
    {
        int errorClass = 0, errorCode = 0;
        myModule.getHTTPprotocolError(httpProfile, &errorClass, &errorCode);
        printf("The HTTP request failed! Error class: %d  code: %d\n", errorClass, errorCode);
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
        printf("Could not read the size of %s\n", filename);
        return nullptr;
    }
    uint8_t *contents = (uint8_t *)calloc(fileSize + 1, 1); // + 1 for a NULL - so the body can be treated as text
    if (contents == nullptr)
    {
        printf("Could not allocate %d bytes\n", fileSize);
        return nullptr;
    }
    if (myModule.getFileContents(filename, (char *)contents) != IRIDIUM_9604_SUCCESS)
    {
        printf("Could not read %s\n", filename);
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
    size_t jsonSize = strlen(CONFIG_EXAMPLE_ZTP_TOKEN) + (uniqidLen * 2) + (monverLen * 2) + 128;
    char *json = (char *)calloc(jsonSize, 1);
    if (json == nullptr)
        return false;
    int len = snprintf(json, jsonSize, "{\"token\":\"%s\",\"messages\":{\"UBX-SEC-UNIQID\":\"", CONFIG_EXAMPLE_ZTP_TOKEN);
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
        printf("Could not write %s\n", ztpRequestFile);
        return false;
    }

    if (!configureHTTPS(ztpServer))
    {
        printf("Could not configure HTTPS!\n");
        return false;
    }

    printf("Sending the ZTP request to https://%s%s\n", ztpServer, ztpPath);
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
        printf("The ZTP request failed! HTTP status: %d\n%s\n", status, (const char *)body);
        free(contents);
        return false;
    }

    // Response: {"chipcode":"...","serviceUrl":"https://...","allowedData":...}
    bool found = jsonGetString((const char *)body, "chipcode", chipcode, chipcodeSize) &&
                 jsonGetString((const char *)body, "serviceUrl", serviceUrl, serviceUrlSize);
    if (found)
    {
        printf("Received the chipcode\n"); // For security, the chipcode is not printed
        const char *allowed = strstr((const char *)body, "\"allowedData\"");
        if (allowed != nullptr)
        {
            printf("Allowed data: ");
            for (const char *p = allowed + 13; (*p != '\0') && (*p != '}'); p++)
                if ((*p != ':') && (*p != ' '))
                    putchar(*p);
            printf("\n");
        }
    }
    else
        printf("The ZTP response does not contain the chipcode and the service URL!\n");
    free(contents);
    return found;
}

// Download the AssistNow Live Orbits data into a file
static bool getLiveOrbits(const char *chipcode, const char *serviceUrl)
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
             encodedChipcode, liveOrbitsData, liveOrbitsGNSS);

    if (!configureHTTPS(serverName))
    {
        printf("Could not configure HTTPS!\n");
        return false;
    }

    printf("Requesting the AssistNow Live Orbits data from https://%s%s\n", serverName, path); // The chipcode is not printed
    httpResultSeen = false;
    IRIDIUM_9604_error_t err = myModule.sendHTTPGET(httpProfile, request, assistNowFile);
    return (err == IRIDIUM_9604_SUCCESS) && waitForHTTPResult(60000);
}

// Send the AssistNow data (UBX-MGA messages) to the GNSS, one message at a time.
// Note: +UGUBX returns "no message" for each one. The GNSS's UBX-MGA-ACK messages are not passed back by the module,
// so the result is checked with UBX-NAV-ORB instead (see printOrbitDatabase)
static void pushAssistNowData(const uint8_t *data, size_t dataLen)
{
    size_t numMessages = 0, numFailed = 0;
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
        char *hex = (char *)malloc((msgLen * 2) + 1);
        if (hex == nullptr)
            break;
        bytesToHex(&data[offset], msgLen, hex, true);
        if (myModule.sendUBX(hex) != IRIDIUM_9604_SUCCESS)
            numFailed++;
        free(hex);
        numMessages++;
        if ((numMessages % 25) == 0)
        {
            printf("  %u messages sent\n", (unsigned)numMessages);
            fflush(stdout);
        }
        offset += msgLen;
    }
    printf("Sent %u MGA messages in %.1f seconds (%u failed)\n", (unsigned)numMessages, (millis() - start) / 1000.0, (unsigned)numFailed);
}

// Poll UBX-NAV-ORB and print, for each GNSS, how many satellites have usable ephemeris and almanac data - and how many
// of those came from AssistNow (external aiding) - and how many have usable AssistNow Offline / Predictive Orbits data
static void printOrbitDatabase(void)
{
    static uint8_t navOrb[1024];
    size_t len = pollUBX(UBX_CLASS_NAV, UBX_NAV_ORB, navOrb, sizeof(navOrb));
    if (len < 16)
    {
        printf("Could not poll UBX-NAV-ORB\n");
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
    printf("Orbit database (UBX-NAV-ORB): satellites with usable data (from AssistNow)\n");
    bool none = true;
    for (int g = 0; g < 8; g++)
    {
        if ((eph[g] > 0) || (alm[g] > 0) || (predicted[g] > 0))
        {
            printf("  %-8s ephemeris: %2u (%2u)  almanac: %2u (%2u)  predicted orbits: %2u\n", gnssNames[g], eph[g], ephAided[g],
                   alm[g], almAided[g], predicted[g]);
            none = false;
        }
    }
    if (none)
        printf("  (none)\n");
}

// ---------------------------------------------------------------------------------------------

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    waitForKey("Press any key to begin");

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

    if (useAssistNow && (strlen(CONFIG_EXAMPLE_ZTP_TOKEN) == 0))
        freeze("Please set your ZTP token with: idf.py menuconfig -> \"Example Configuration\". Freezing...");

    beginModule(myModule);
    selectRAT(myModule, IRIDIUM_9604_RAT_LTE_CAT_M1);
    printf("\n");

    std::string currentOperator = "";
    // First check to see if we are connected to an operator:
    if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
        printf("Connected to: %s\n", currentOperator.c_str());
    else
        freeze("The Iridium 9604 is not yet connected to an operator. Please use the previous examples to connect. Or wait and retry. Freezing...");

    // The Iridium 9604 does not support the SARA-R5's AT+UPSD / AT+UPSDA data profiles. Its internal TCP/IP stack uses
    // the PDP (Packet Data Protocol) context set by AT+UDCONF=19 (cid 1 - the default EPS bearer), which the network
    // activates during the LTE attach. Check that PDP context is active - and activate it if it is not
    int pdpCid = 1;
    if (myModule.getDefaultPDPcontext(&pdpCid) != IRIDIUM_9604_SUCCESS)
        printf("Warning: getDefaultPDPcontext failed. Assuming PDP context 1\n");
    bool pdpActive = false;
    if ((myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS) || !pdpActive)
    {
        printf("Activating PDP context %d\n", pdpCid);
        if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
            freeze("activatePDPcontext failed! Freezing...");
    }

    // Turn the GNSS on, with no aiding: this example provides the aiding data itself.
    // gpsSetAiding does nothing if the GNSS is already on with the same aiding mode and systems
    if (myModule.gpsSetAiding(GNSS_AIDING_MODE_NONE, gnssSystems) != IRIDIUM_9604_SUCCESS)
        freeze("gpsSetAiding failed! Freezing...");

    // Disable the NMEA messages. (A previous example may have left them enabled.) NMEA URCs arriving during the
    // file reads would only slow things down. This example uses UBX-NAV-STATUS instead
    if (myModule.disableAllNMEA() != IRIDIUM_9604_SUCCESS)
        printf("Warning: disableAllNMEA failed!\n");

    // ZTP and the AssistNow data request
    uint8_t *assistNowContents = nullptr; // The AssistNow file contents
    uint8_t *assistNowData = nullptr;     // The MGA messages (after the HTTP header)
    size_t assistNowDataLen = 0;
    if (useAssistNow)
    {
        // Poll UBX-SEC-UNIQID and UBX-MON-VER. ZTP needs both. (For privacy, the unique ID is not printed)
        uniqidLen = pollUBX(UBX_CLASS_SEC, UBX_SEC_UNIQID, uniqid, sizeof(uniqid));
        monverLen = pollUBX(UBX_CLASS_MON, UBX_MON_VER, monver, sizeof(monver));
        if ((uniqidLen == 0) || (monverLen == 0))
            freeze("Could not poll UBX-SEC-UNIQID and UBX-MON-VER! Freezing...");
        printf("GNSS: %s\n", (const char *)&monver[6]); // The software version (NULL-terminated)

        // Get the chipcode. This example runs ZTP every time. The chipcode is unique to this GNSS and does not change:
        // it is beneficial to save it - securely, e.g. in encrypted NVS - and only repeat ZTP if the AssistNow data
        // request fails. (See the note at the top of this file)
        static char chipcode[256];
        static char serviceUrl[256];
        if (!getChipcode(chipcode, sizeof(chipcode), serviceUrl, sizeof(serviceUrl)))
            freeze("ZTP failed! Freezing...");

        if (!getLiveOrbits(chipcode, serviceUrl))
            freeze("The AssistNow Live Orbits request failed! Freezing...");
        memset(chipcode, 0, sizeof(chipcode)); // Clear the chipcode from RAM

        int status = 0;
        assistNowContents = readHTTPresponse(assistNowFile, &status, &assistNowData, &assistNowDataLen);
        if (assistNowContents == nullptr)
            freeze("Could not read the AssistNow data! Freezing...");
        if ((status != 0) && (status != 200)) // status is 0 if the file has no HTTP status line
        {
            printf("The AssistNow request failed! HTTP status: %d\n%s\n", status, (const char *)assistNowData);
            freeze("Freezing...");
        }
        printf("Received %u bytes of AssistNow data\n", (unsigned)assistNowDataLen);
    }

    // Restart the GNSS, so we can measure the Time To First Fix: power it off and on again
    printf("Restarting the GNSS\n");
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
        printf("Cold-starting the GNSS\n");
        if (myModule.sendUBXmessage(UBX_CLASS_CFG, UBX_CFG_RST, cfgRst, sizeof(cfgRst)) != IRIDIUM_9604_SUCCESS)
            printf("Warning: the cold start (UBX-CFG-RST) failed!\n");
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
        printf("Sending the AssistNow data to the GNSS\n");
        pushAssistNowData(assistNowData, assistNowDataLen);
        free(assistNowContents);
    }

    // Check what the GNSS knows
    printOrbitDatabase();

    // Poll UBX-NAV-STATUS once per second. Its ttff field is the Time To First Fix (ms) since the GNSS started.
    // For privacy, the position is not printed
    printf("Waiting for the first fix...\n");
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
            printf("Time since GNSS start: %.1fs  Fix: %s\n", msss / 1000.0, gpsFix <= 5 ? fixTypes[gpsFix] : "?");
            if (ttff > 0)
            {
                printf("\nTime To First Fix: %.1f seconds (%s)\n", ttff / 1000.0, useAssistNow ? "with AssistNow Live Orbits" : "without AssistNow");
                break;
            }
        }
        else
            printf("Could not poll UBX-NAV-STATUS\n");
        unsigned long elapsed = millis() - loopStart; // Poll once per second. (The poll itself takes a while)
        if (elapsed < 1000)
            delay(1000 - elapsed);
    }
    if ((millis() - start) >= 120000)
        printf("No fix after 120 seconds. Check the antenna and the view of the sky\n");

    printf("\nDone\n");
}
