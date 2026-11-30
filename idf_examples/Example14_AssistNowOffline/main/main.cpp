/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * u-blox AssistNow Offline - using the Iridium 9604's internal GNSS
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example14_AssistNowOffline.ino
 *
 * The Iridium 9604 contains a u-blox M10 GNSS. The module can download an AssistNow Offline file from the u-blox
 * (Trident IoT) server over its LTE-M data connection and store it. AssistNow Offline data is valid for up to 5 weeks.
 * When AssistNow Offline aiding is enabled, the module loads the data for the current date into the GNSS.
 * This reduces the Time To First Fix. The GNSS also needs the time, so the module's clock must be correct.
 *
 * This example:
 *   * Sets the module's clock using NTP
 *   * Configures the AssistNow server and token (AT+UGSRV)
 *   * Enables the assisted GNSS indication URC (AT+UGIND) and sets a callback for it (+UUGIND)
 *   * Downloads the AssistNow Offline file into the module (AT+UGAOS=2)
 *   * Optionally cold-starts the GNSS (UBX-CFG-RST, sent with AT+UGUBX), so it forgets its ephemeris, almanac etc.
 *   * Enables AssistNow Offline aiding (AT+UGPS=1,2,<systems>)
 *   * Polls the NMEA GGA message once per second and prints the Time To First Fix (TTFF)
 *
 * Set useAssistNow to false to see how long the first fix takes without AssistNow.
 * You only need to download the file once every few weeks. Set downloadFile to false to use the stored file.
 *
 * For privacy, this example does not print the position. It only prints the fix quality, the number of
 * satellites in use and the HDOP.
 *
 * You will need an AssistNow token. Set it with: idf.py menuconfig -> "Example Configuration"
 * This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect: ESP32 TX to Iridium 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
 * Set the UART port, baud rate, GPIO pins and AssistNow token with: idf.py menuconfig -> "Example Configuration"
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
static const bool coldStart = true;    // Set this to false to keep the GNSS's existing ephemeris, almanac, position and time
static const bool downloadFile = true; // Set this to false to use the AssistNow Offline file already stored in the module

// The GNSS systems to use. Cast the sum
static const IRIDIUM_9604_gnss_system_t gnssSystems = (IRIDIUM_9604_gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_SBAS | GNSS_SYSTEM_GALILEO);

#include <time.h>

static const char *ntpServer = "pool.ntp.org"; // The Network Time Protocol Server

// AssistNow Offline: set your token in menuconfig
static const char assistNowOfflineServer[] = "offline-live1.services.u-blox.com";
static const char getQuery[] = "GetOfflineData.ashx?";
static const char tokenPrefix[] = "token=";
static const char tokenSuffix[] = ";";
static const char getGNSS[] = "gnss=gps,glo;";            // GNSS can be: gps,qzss,glo,bds,gal
static const char getFormat[] = "format=mga;";            // Data format. Leave set to mga for M8 onwards. Can be aid.
static const char getPeriod[] = "period=1;";              // Optional. The number of weeks into the future that the data will be valid. Can be 1-5. Default = 4.
static const char getMgaResolution[] = "resolution=1;";   // Optional. Data resolution: 1 = every day; 2 = every other day; 3 = every 3rd day.

// Get the time from an NTP server using a UDP socket
static bool getNTPTime(uint8_t *y, uint8_t *mo, uint8_t *d, uint8_t *h, uint8_t *min, uint8_t *s)
{
    const int serverPort = 123;     // NTP requests are to port 123
    const int NTP_PACKET_SIZE = 48; // NTP time stamp is in the first 48 bytes of the message
    uint8_t packetBuffer[NTP_PACKET_SIZE]; // buffer to hold incoming and outgoing packets

    // Initialize values needed to form NTP request
    memset(packetBuffer, 0, NTP_PACKET_SIZE);
    packetBuffer[0] = 0b11100011; // LI, Version, Mode
    packetBuffer[1] = 0;          // Stratum, or type of clock
    packetBuffer[2] = 6;          // Polling Interval
    packetBuffer[3] = 0xEC;       // Peer Clock Precision
    // 8 bytes of zero for Root Delay & Root Dispersion
    packetBuffer[12] = 49;
    packetBuffer[13] = 0x4E;
    packetBuffer[14] = 49;
    packetBuffer[15] = 52;

    // Allocate a UDP socket to talk to the NTP server
    int socketNum = myModule.socketOpen(IRIDIUM_9604_UDP);
    if (socketNum == -1)
    {
        printf("getNTPTime: socketOpen failed!\n");
        return (false);
    }
    printf("getNTPTime: using socket %d\n", socketNum);

    // Send the request - NTP uses UDP
    if (myModule.socketWriteUDP(socketNum, ntpServer, serverPort, (const char *)packetBuffer, NTP_PACKET_SIZE) != IRIDIUM_9604_SUCCESS)
    {
        printf("getNTPTime: socketWrite failed!\n");
        myModule.socketClose(socketNum); // Be nice. Close the socket
        return (false);
    }

    // Wait up to 10 seconds for the response
    unsigned long requestTime = millis();
    while (millis() - requestTime < 10000)
    {
        // We could use the Socket Read Callback to get the data, but, just for giggles,
        // and to prove it works, let's poll the arrival of the data manually...
        int avail = 0;
        if (myModule.socketReadAvailableUDP(socketNum, &avail) != IRIDIUM_9604_SUCCESS)
        {
            printf("getNTPTime: socketReadAvailable failed!\n");
            myModule.socketClose(socketNum); // Be nice. Close the socket
            return (false);
        }

        if (avail >= NTP_PACKET_SIZE) // Is enough data available?
        {
            if (avail > NTP_PACKET_SIZE) // Too much data?
                printf("getNTPTime: too much data received! Length: %d. Reading %d bytes...\n", avail, NTP_PACKET_SIZE);

            if (myModule.socketReadUDP(socketNum, NTP_PACKET_SIZE, (char *)packetBuffer) != IRIDIUM_9604_SUCCESS)
            {
                printf("getNTPTime: socketRead failed!\n");
                myModule.socketClose(socketNum); // Be nice. Close the socket
                return (false);
            }

            // Extract the time from the reply
            printf("getNTPTime: received %d bytes. Extracting the time...\n", avail);

            // The timestamp starts at byte 40 of the received packet and is four bytes, or two words, long.
            uint32_t secsSince1900 = ((uint32_t)packetBuffer[40] << 24) | ((uint32_t)packetBuffer[41] << 16) | ((uint32_t)packetBuffer[42] << 8) | packetBuffer[43];
            printf("getNTPTime: seconds since Jan 1 1900 = %lu\n", (unsigned long)secsSince1900);

            // Now convert NTP time into everyday time. Unix time starts on Jan 1 1970. In seconds, that's 2208988800:
            const uint32_t seventyYears = 2208988800UL;
            uint32_t epoch = secsSince1900 - seventyYears;
            printf("getNTPTime: Unix time = %lu\n", (unsigned long)epoch);

            // Instead of calculating the year, month, day, etc. manually, let's use time_t and tm to do it for us!
            time_t dateTime = epoch;
            struct tm theTime;
            gmtime_r(&dateTime, &theTime);

            // Load the time into y, mo, d, h, min, s
            *y = theTime.tm_year - 100; // tm_year is years since 1900. Convert to years since 2000.
            *mo = theTime.tm_mon + 1;   // tm_mon starts at zero. Add 1 for January.
            *d = theTime.tm_mday;
            *h = theTime.tm_hour;
            *min = theTime.tm_min;
            *s = theTime.tm_sec;

            printf("getNTPTime: YY/MM/DD HH:MM:SS : %02d/%02d/%02d %02d:%02d:%02d\n", *y, *mo, *d, *h, *min, *s);

            myModule.socketClose(socketNum); // Be nice. Close the socket
            return (true);                   // We are done!
        }

        delay(100); // Wait before trying again
    }

    printf("getNTPTime: no NTP data received!\n");
    myModule.socketClose(socketNum); // Be nice. Close the socket
    return (false);
}

// processGNSSAidingIndication is called when the +UUGIND URC arrives
// aidMode 0: result contains the active GNSS systems
// Otherwise: aidMode is the aiding mode (2 = AssistNow Offline) and result is the result code (0 = no error)
static void processGNSSAidingIndication(int aidMode, int result)
{
    if (aidMode == 0)
    {
        printf("\nGNSS aiding indication: the active GNSS systems are: %d\n", result);
        return;
    }
    const char *modeName = "";
    if (aidMode == 1) modeName = " (local aiding)";
    else if (aidMode == 2) modeName = " (AssistNow Offline)";
    else if (aidMode == 4) modeName = " (AssistNow Online)";
    else if (aidMode == 8) modeName = " (AssistNow Autonomous)";
    const char *resultName = "";
    if (result == 0) resultName = " (no error)";
    else if (result == 16) resultName = " (authentication token missing)";
    printf("\nGNSS aiding indication: aiding mode %d%s result: %d%s\n", aidMode, modeName, result, resultName);
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    waitForKey("Press any key to begin");

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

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

    // Get the time from an NTP server and use it to set the clock
    uint8_t y, mo, d, h, min, s;
    if (!getNTPTime(&y, &mo, &d, &h, &min, &s))
        freeze("getNTPTime failed! Freezing...");

    // Set the Iridium 9604's RTC. Set the time zone to zero so the clock uses UTC
    if (myModule.setClock(y, mo, d, h, min, s, 0) != IRIDIUM_9604_SUCCESS)
        freeze("setClock failed! Freezing...");

    // Read and print the clock
    printf("The UTC time is: %s\n", myModule.clock().c_str());

    // Enable the assisted GNSS indication URC (+UUGIND) and set the callback for it
    myModule.setGNSSAidingCallback(&processGNSSAidingIndication);
    if (myModule.setGNSSAidingIndication(true) != IRIDIUM_9604_SUCCESS)
        printf("Warning: setGNSSAidingIndication failed!\n");

    // Configure the AssistNow server (AT+UGSRV):
    //  The primary and secondary servers are nullptr: the module keeps its stored (factory-programmed) servers
    //  days 14: the AssistNow Offline data is valid for 14 days. (Allowed values: 1, 2, 3, 5, 7, 10 and 14.)
    //    (days overrides period: the period (4 weeks) is ignored)
    //  resolution 1: one set of data for every day
    //  GNSS types 5: GPS + Galileo
    //  mode 2 and data type 15: these are for AssistNow Online (see Example12)
    if (myModule.gpsAidingServerConf(nullptr, nullptr, CONFIG_EXAMPLE_ASSISTNOW_TOKEN, 14, 4, 1, 5, 2, 15) != IRIDIUM_9604_SUCCESS)
        freeze("gpsAidingServerConf failed! Freezing...");

    if (useAssistNow && downloadFile)
    {
        // Download the AssistNow Offline file into the module (AT+UGAOS=2). The command returns when the data is valid
        // or an error occurs. The +UUGIND URC reports the result too. The file is stored in the module.
        printf("Downloading the AssistNow Offline file. This can take a while...\n");
        unsigned long downloadStart = millis();
        if (myModule.gpsRequestAiding(GNSS_AIDING_REQUEST_ASSISTNOW_OFFLINE) != IRIDIUM_9604_SUCCESS)
            printf("Warning: gpsRequestAiding failed!\n");
        else
            printf("The AssistNow Offline download took %.1f seconds\n", (millis() - downloadStart) / 1000.0);
    }

    // Turn the GNSS on, with no aiding. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS)
    // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
    // gpsSetAiding does nothing if the GNSS is already on with the same aiding mode and systems
    if (myModule.gpsSetAiding(GNSS_AIDING_MODE_NONE, gnssSystems) != IRIDIUM_9604_SUCCESS)
        freeze("gpsSetAiding failed! Freezing...");

    if (coldStart)
    {
        // Cold-start the GNSS: send UBX-CFG-RST (class 0x06, ID 0x04) with AT+UGUBX
        // navBbrMask 0xFFFF: clear everything (ephemeris, almanac, health, ionosphere, position, clock drift, time ...)
        // resetMode 0x02: controlled software reset (GNSS only)
        // UBX-CFG-RST is not acknowledged, so there is no response
        const uint8_t cfgRst[] = {0xFF, 0xFF, 0x02, 0x00};
        printf("Cold-starting the GNSS\n");
        if (myModule.sendUBXmessage(0x06, 0x04, cfgRst, sizeof(cfgRst)) != IRIDIUM_9604_SUCCESS)
            printf("Warning: the cold start (UBX-CFG-RST) failed!\n");
        delay(1000); // Give the GNSS time to restart
    }

    unsigned long startTime = millis(); // Start the TTFF measurement

    if (useAssistNow)
    {
        // Enable AssistNow Offline aiding. The aiding mode can be changed without powering off the GNSS.
        // The module loads the stored AssistNow Offline data into the GNSS
        printf("Enabling AssistNow Offline aiding\n");
        if (myModule.gpsSetAiding(GNSS_AIDING_MODE_ASSISTNOW_OFFLINE, gnssSystems) != IRIDIUM_9604_SUCCESS)
            freeze("gpsSetAiding (AssistNow Offline) failed! Freezing...");
    }
    else
    {
        printf("Not using AssistNow\n");
    }

    // Enable the NMEA GGA message: one message per navigation solution (rate 1); save it in the module's memory buffer
    if (myModule.setNMEAoutput("GGA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
        printf("Warning: setNMEAoutput GGA failed!\n");

    printf("Waiting for the first fix...\n");

    bool firstFix = false; // Becomes true when the first fix arrives

    while (true)
    {
        myModule.bufferedPoll(); // Process any URCs (+UUGIND)

        // getNMEA reads the module's NMEA memory buffer (AT+UGNMEA?)
        if (myModule.getNMEA("GGA"))
        {
            nmeaMessage *msg = myModule.getNmeaMessageByName("GGA");

            // For privacy, the position is not printed
            std::string quality = myModule.getNmeaMessageField(msg, "quality"); // 0 = no fix, 1 = GNSS fix, 2 = DGNSS (SBAS) fix, 6 = estimated
            std::string numSV = myModule.getNmeaMessageField(msg, "numSV");
            std::string hdop = myModule.getNmeaMessageField(msg, "HDOP");

            printf("Time: %.1fs  Fix quality: %s  Satellites: %s  HDOP: %s\n", (millis() - startTime) / 1000.0,
                   quality.length() > 0 ? quality.c_str() : "0", numSV.length() > 0 ? numSV.c_str() : "0",
                   hdop.length() > 0 ? hdop.c_str() : "-");

            if ((!firstFix) && ((quality == "1") || (quality == "2")))
            {
                firstFix = true;
                printf("\nTime To First Fix: %.1f seconds (%s)\n\n", (millis() - startTime) / 1000.0,
                       useAssistNow ? "with AssistNow Offline" : "without AssistNow");
            }
        }

        delay(1000);
    }
}
