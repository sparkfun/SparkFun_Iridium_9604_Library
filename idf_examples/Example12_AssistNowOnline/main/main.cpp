/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * u-blox AssistNow Online
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example12_AssistNowOnline.ino
 *
 * This example downloads AssistNow Online data via HTTP (using the Iridium 9604 LTE-M connection) and
 * pushes it to an external u-blox GNSS module connected via I2C - using the SparkFun u-blox GNSS v4 library.
 * This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect: ESP32 TX to Iridium 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
 * Set the UART port, baud rate and GPIO pins with: idf.py menuconfig -> "Example Configuration"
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
#include "driver/i2c_master.h"
#include "SparkFun_u-blox_GNSS_v4.h" // The SparkFun u-blox GNSS v4 component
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

static SFE_UBLOX_GNSS myGNSS; // The external u-blox GNSS module - connected via I2C

// Create the I2C bus and begin the GNSS. Freezes if the GNSS is not detected
static void beginGNSS(void)
{
    i2c_master_bus_config_t busConfig = {};
    busConfig.i2c_port = I2C_NUM_0;
    busConfig.sda_io_num = (gpio_num_t)CONFIG_EXAMPLE_I2C_SDA_GPIO;
    busConfig.scl_io_num = (gpio_num_t)CONFIG_EXAMPLE_I2C_SCL_GPIO;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = 7;
    busConfig.flags.enable_internal_pullup = false; // u-blox modules have their own internal active pull-ups
    i2c_master_bus_handle_t i2cBus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &i2cBus));

    // myGNSS.enableDebugging(); // Uncomment this line to enable helpful GNSS debug messages on the console

    if (myGNSS.begin(i2cBus) == false) // Connect to the u-blox module using the I2C bus
        freeze("u-blox GPS not detected at default I2C address. Please check wiring. Freezing.");
    printf("u-blox module connected\n");
}

// AssistNow Online: set your token in menuconfig
static const char assistNowServer[] = "online-live1.services.u-blox.com";
static const char getQuery[] = "GetOnlineData.ashx?";
static const char tokenPrefix[] = "token=";
static const char tokenSuffix[] = ";";
static const char getGNSS[] = "gnss=gps,glo;";              // GNSS can be: gps,qzss,glo,bds,gal
static const char getDataType[] = "datatype=eph,alm,aux;"; // Data type can be: eph,alm,aux,pos

static volatile bool httpResultSeen = false; // Flag to indicate that the HTTP URC was received

// processHTTPcommandResult is provided to the library via a callback setter -- setHTTPCommandCallback. (See below.)
static void processHTTPcommandResult(int profile, int command, int result)
{
    printf("\nHTTP Command Result:  profile: %d  command: %d  result: %d%s\n", profile, command, result,
           result == 0 ? " (fail)" : (result == 1 ? " (success)" : ""));

    // Get and print the most recent HTTP protocol error
    int error_class;
    int error_code;
    myModule.getHTTPprotocolError(0, &error_class, &error_code);
    printf("Most recent HTTP protocol error:  class: %d  code: %d%s\n", error_class, error_code, error_code == 0 ? " (no error)" : "");

    httpResultSeen = true; // Set the flag
}

// HTTP GET theRequest from theServer. Store the result in theFilename (in the module file system)
static bool httpGET(const char *theServer, const char *theRequest, const char *theFilename)
{
    printf("HTTP GET is https://%s%s\n", theServer, theRequest);
    printf("The data will be stored in: %s\n", theFilename);

    // Reset HTTP profile 0
    myModule.resetHTTPprofile(0);

    // Set the server name
    myModule.setHTTPserverName(0, theServer);

    // Use HTTPS
    myModule.setHTTPsecure(0, false); // Setting this to true causes the GET to fail. Maybe due to the default CMNG profile?

    // Set a callback to process the HTTP command result
    myModule.setHTTPCommandCallback(&processHTTPcommandResult);

    httpResultSeen = false; // Clear the flag

    // HTTP GET
    myModule.sendHTTPGET(0, theRequest, theFilename);

    // Wait for 20 seconds while calling bufferedPoll to process the HTTP result
    printf("Waiting up to 20 seconds for the HTTP Result");
    fflush(stdout);
    int i = 0;
    while ((i < 2000) && (httpResultSeen == false))
    {
        myModule.bufferedPoll(); // Keep processing data from the Iridium 9604 so we can catch the HTTP command result
        i++;
        delay(10);
        if (i % 100 == 0)
        {
            printf(".");
            fflush(stdout);
        }
    }
    printf("\n");

    if (httpResultSeen == false)
    {
        printf("HTTP GET failed!\n");
        return false;
    }

    int fileSize;
    if (myModule.getFileSize(theFilename, &fileSize) != IRIDIUM_9604_SUCCESS)
    {
        printf("No file written?!\n");
        return false;
    }

    printf("File size is: %d\n", fileSize);
    return true;
}

// Read the AssistNow data from the file and push it to the GNSS
static void pushFileToGNSS(const char *theFilename, bool skipTime)
{
    int fileSize;
    if (myModule.getFileSize(theFilename, &fileSize) != IRIDIUM_9604_SUCCESS)
        freeze("getFileSize failed! Freezing...");

    printf("AssistNow file size is: %d\n", fileSize);

    // Read the data from file
    char *theAssistData = new char[fileSize];
    if (myModule.getFileContents(theFilename, theAssistData) != IRIDIUM_9604_SUCCESS)
        freeze("getFileContents failed! Freezing...");

    // Push the AssistNow data. Use ACKs.
    myGNSS.setAckAiding(1);       // Make sure the GNSS will ACK the data
    myGNSS.setI2CpollingWait(1);  // Use a short polling wait while pushing the data
    myGNSS.pushAssistNowData(skipTime, (const uint8_t *)theAssistData, fileSize, SFE_UBLOX_MGA_ASSIST_ACK_YES, 100);
    delete[] theAssistData;
    myGNSS.setI2CpollingWait(125); // Back to the default polling wait
}

// Print the GNSS position
static void printPosition(void)
{
    long latitude = myGNSS.getLatitude();
    long longitude = myGNSS.getLongitude();
    long altitude = myGNSS.getAltitude();
    uint8_t SIV = myGNSS.getSIV();
    uint8_t fixType = myGNSS.getFixType();
    static const char *fixNames[] = {"No fix", "Dead reckoning", "2D", "3D", "GNSS + Dead reckoning", "Time only"};
    printf("Lat: %ld Long: %ld (degrees * 10^-7) Alt: %ld (mm) SIV: %d Fix: %s\n", latitude, longitude, altitude, SIV,
           fixType <= 5 ? fixNames[fixType] : "");
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    waitForKey("Wait for the Iridium 9604 NI LED to light up - then press any key to begin");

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

    // Start the GNSS
    beginGNSS();
    myGNSS.setI2COutput(COM_TYPE_UBX); // Turn off NMEA noise

    // Request the AssistNow data from the server. Data is stored in the module's file system.
    const char *theFilename = "assistnow_online.ubx"; // The file that will contain the AssistNow Online data
    char theRequest[256];
    snprintf(theRequest, sizeof(theRequest), "/%s%s%s%s%s%s", getQuery, tokenPrefix, CONFIG_EXAMPLE_ASSISTNOW_TOKEN, tokenSuffix, getGNSS, getDataType);
    if (httpGET(assistNowServer, theRequest, theFilename) == false)
        freeze("getAssistNowOnlineData failed! Freezing...");

    // Push the AssistNow data to the GNSS
    pushFileToGNSS(theFilename, false);

    while (true)
    {
        // Print the UBX-NAV-PVT data so we can see how quickly the fixType goes to 3D
        printPosition();
        delay(1000);
    }
}
