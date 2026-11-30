/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NTRIP client - with callbacks
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example15_GNSS_NTRIP_Caster_With_Callbacks.ino
 *
 * This example connects to an NTRIP caster via TCP (using the Iridium 9604 LTE-M connection) and pushes the
 * RTCM correction data to an external u-blox RTK GNSS module (e.g. ZED-F9P) connected via I2C - using the
 * SparkFun u-blox GNSS v4 library. It uses the socket read callback, and GNSS callbacks for GGA and PVT.
 * This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.
 *
 * Why an external GNSS? The u-blox M10 GNSS built-in to the Iridium 9604 cannot use RTK corrections: its firmware does
 * not support RTCM. (u-blox: "The firmware does not support any version of the RTCM standard".) It is a single-band
 * (L1) receiver, so it cannot achieve an RTK fix. AT+UGUBX could pass UBX messages to it, but not RTCM.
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

#include "mbedtls/base64.h"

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

// The NTRIP caster - set these in menuconfig
static const char casterHost[] = CONFIG_EXAMPLE_CASTER_HOST;
static const uint16_t casterPort = CONFIG_EXAMPLE_CASTER_PORT;
static const char casterUser[] = CONFIG_EXAMPLE_CASTER_USER;
static const char casterUserPW[] = CONFIG_EXAMPLE_CASTER_PASSWORD;
static const char mountPoint[] = CONFIG_EXAMPLE_MOUNT_POINT;

static volatile int socketNum = -1;          // The TCP socket number. -1 indicates invalid/closed socket
static volatile bool connectionOpen = false; // Flag to indicate if the connection to the NTRIP Caster is open
static volatile unsigned long lastReceivedRTCM_ms; // Record when data last arrived - so we can time out if required

static const unsigned long maxTimeBeforeHangup_ms = 20000UL; // If we fail to get a complete RTCM frame after 20s, then disconnect from caster

// Print the PVT data
static void printPVT(double latitude, double longitude, double altitude, uint8_t fixType, uint8_t carrSoln, uint32_t hAcc)
{
    static const char *fixNames[] = {" (None)", " (Dead Reckoning)", " (2D)", " (3D)", " (GNSS + Dead Reckoning)", " (Time Only)"};
    static const char *carrNames[] = {" (None)", " (Floating)", " (Fixed)"};
    printf("Lat: %.7f  Long: %.7f  Height: %.3f  Fix: %d%s  Carrier Solution: %d%s  Horizontal Accuracy Estimate: %lu (mm)\n",
           latitude / 10000000.0, longitude / 10000000.0, altitude / 1000.0,
           fixType, fixType <= 5 ? fixNames[fixType] : " (UNKNOWN)",
           carrSoln, carrSoln <= 2 ? carrNames[carrSoln] : " (UNKNOWN)",
           (unsigned long)hAcc);
}

// Push a GGA sentence to the caster - with CR LF
static void pushGGA(int theSocket, const char *sentence)
{
    std::string gga = sentence;
    while ((gga.length() > 0) && ((gga.back() == '\r') || (gga.back() == '\n') || (gga.back() == ' ')))
        gga.pop_back(); // Trim
    gga += "\r\n";
    printf("Pushing GGA to server: %s", gga.c_str());
    myModule.socketWrite(theSocket, gga);
}

// Callback: pushGPGGA will be called when new GPGGA NMEA data arrives
// Note: the GNSS library and the Iridium 9604 library both have a class called nmeaMessage. The Iridium 9604 classes
// are inside namespace SparkFun_Iridium_9604. Use :: to select the GNSS library's (global) classes.
static void pushGPGGA(::nmeaCallbackDataCommon_t *theData)
{
    if (connectionOpen)
    {
        ::nmeaMessage *msg = myGNSS.getNmeaMessagePtr(theData);
        const char *sentence = (const char *)(msg->_callbackStorage + ((uint32_t)msg->_callbackReadIndex * msg->_messageLength));
        pushGGA(socketNum, sentence);
    }
}

// Callback: printPVTdata will be called when new NAV PVT data arrives
static void printPVTdata(ubxCallbackDataCommon_t *theData)
{
    ubxMessage *msg = myGNSS.getUbxMessagePtr(theData);
    printPVT(myGNSS.getUbxMessageFieldCallback(msg, "lat"), myGNSS.getUbxMessageFieldCallback(msg, "lon"),
             myGNSS.getUbxMessageFieldCallback(msg, "hMSL"), (uint8_t)myGNSS.getUbxMessageFieldCallback(msg, "fixType"),
             (uint8_t)myGNSS.getUbxMessageFieldCallback(msg, "carrSoln"), (uint32_t)myGNSS.getUbxMessageFieldCallback(msg, "hAcc"));
}

// processSocketData is provided to the Iridium 9604 library via a callback setter -- setSocketReadCallbackPlus. (See below.)
static void processSocketData(int socket, const char *theData, int dataLength, SfeIPAddress remoteAddress, int remotePort)
{
    printf("processSocketData: Data received on socket %d. Length is %d", socket, dataLength);
    if (connectionOpen)
    {
        printf(". Pushing it to the GNSS...\n");
        myGNSS.pushRawData((uint8_t *)theData, (size_t)dataLength);
        lastReceivedRTCM_ms = millis(); // Update lastReceivedRTCM_ms
    }
    else
        printf("\n");
}

// processSocketClose is provided to the Iridium 9604 library via a callback setter -- setSocketCloseCallback. (See below.)
static void processSocketClose(int socket)
{
    printf("processSocketClose: Socket %d closed!\n", socket);
    if (socket == socketNum)
    {
        socketNum = -1;
        connectionOpen = false;
    }
}

static void closeConnection(int *theSocket, bool *connectionIsOpen)
{
    // Check the socket is actually open, otherwise we'll get an error when we try to close it
    if (*theSocket >= 0)
    {
        myModule.socketClose(*theSocket);
        printf("closeConnection: Connection closed!\n");
    }
    else
        printf("closeConnection: Connection was already closed!\n");

    *theSocket = -1;           // Clear the socket number to indicate it is closed
    *connectionIsOpen = false; // Flag that the connection is closed
}

// Connect to NTRIP Caster. Return true if the connection is successful.
static bool beginClient(int *theSocket, bool *connectionIsOpen)
{
    // Sanity check - return now if the socket is already open (should be impossible, but still...)
    if (*theSocket >= 0)
    {
        printf("beginClient: Socket is already open%s\n", *connectionIsOpen ? " and the connection is open!" : "!");
        return (false);
    }

    printf("beginClient: Opening TCP socket\n");

    *theSocket = myModule.socketOpen(IRIDIUM_9604_TCP);
    if (*theSocket == -1)
    {
        printf("beginClient: socketOpen failed!\n");
        return (false);
    }

    printf("beginClient: Using socket %d\n", *theSocket);
    printf("beginClient: Connecting to %s on port %d\n", casterHost, casterPort);

    if (myModule.socketConnect(*theSocket, casterHost, casterPort) != IRIDIUM_9604_SUCCESS)
    {
        printf("beginClient: socketConnect failed!\n");
        closeConnection(theSocket, connectionIsOpen);
        return (false);
    }

    printf("beginClient: Connected to %s : %d\n", casterHost, casterPort);
    printf("beginClient: Requesting NTRIP Data from mount point %s\n", mountPoint);

    // Set up the server request (GET)
    const int SERVER_BUFFER_SIZE = 512;
    char *serverRequest = new char[SERVER_BUFFER_SIZE];
    memset(serverRequest, 0, SERVER_BUFFER_SIZE);
    snprintf(serverRequest, SERVER_BUFFER_SIZE, "GET /%s HTTP/1.0\r\nUser-Agent: NTRIP SparkFun u-blox Client v1.0\r\n", mountPoint);

    // Set up the credentials
    const int CREDENTIALS_BUFFER_SIZE = 512;
    char *credentials = new char[CREDENTIALS_BUFFER_SIZE];
    memset(credentials, 0, CREDENTIALS_BUFFER_SIZE);
    if (strlen(casterUser) == 0)
    {
        strncpy(credentials, "Accept: */*\r\nConnection: close\r\n", CREDENTIALS_BUFFER_SIZE - 1);
    }
    else
    {
        // Pass base64 encoded user:pw
        char userCredentials[sizeof(casterUser) + sizeof(casterUserPW) + 1]; // The ':' takes up a spot
        snprintf(userCredentials, sizeof(userCredentials), "%s:%s", casterUser, casterUserPW);

        printf("beginClient: Sending credentials (not printed)\n");

        unsigned char encodedCredentials[(sizeof(userCredentials) * 4 / 3) + 8];
        size_t olen = 0;
        mbedtls_base64_encode(encodedCredentials, sizeof(encodedCredentials), &olen, (const unsigned char *)userCredentials, strlen(userCredentials));
        encodedCredentials[olen] = 0;

        snprintf(credentials, CREDENTIALS_BUFFER_SIZE, "Authorization: Basic %s\r\n", (const char *)encodedCredentials);
    }

    // Add the encoded credentials to the server request
    strncat(serverRequest, credentials, SERVER_BUFFER_SIZE - strlen(serverRequest) - 1);
    strncat(serverRequest, "\r\n", SERVER_BUFFER_SIZE - strlen(serverRequest) - 1);

    printf("beginClient: serverRequest size: %u of %d bytes available\n", (unsigned)strlen(serverRequest), SERVER_BUFFER_SIZE);
    // The server request is not printed: it contains the credentials, base64 encoded - which is not encryption
    printf("beginClient: Sending server request for mount point %s\n", mountPoint);

    // Send the server request
    myModule.socketWrite(*theSocket, (const char *)serverRequest);

    delete[] serverRequest;
    delete[] credentials;

    // Wait up to 5 seconds for response. Poll the number of available bytes. Don't use the callback yet.
    unsigned long startTime = millis();
    int availableLength = 0;
    while (availableLength == 0)
    {
        myModule.socketReadAvailable(*theSocket, &availableLength);
        if (millis() - startTime > 5000)
        {
            printf("beginClient: Caster timed out!\n");
            closeConnection(theSocket, connectionIsOpen);
            return (false);
        }
        delay(100);
    }

    printf("beginClient: server replied with %d bytes\n", availableLength);

    // Check reply
    int connectionResult = 0;
    const size_t RESPONSE_SIZE = 512 * 4;
    char *response = new char[RESPONSE_SIZE];
    memset(response, 0, RESPONSE_SIZE);
    size_t responseSpot = 0;
    while ((availableLength > 0) && (connectionResult == 0)) // Read bytes from the caster and store them
    {
        if ((responseSpot + availableLength) >= (RESPONSE_SIZE - 1)) // Exit the loop if we get too much data
            break;

        myModule.socketRead(*theSocket, availableLength, &response[responseSpot]);
        responseSpot += availableLength;

        if (strstr(response, "200") != NULL) // Look for '200 OK'
        {
            printf("beginClient: 200 seen!\n");
            connectionResult = 200;
        }
        if (strstr(response, "401") != NULL) // Look for '401 Unauthorized'
        {
            printf("beginClient: Hey - your credentials look bad! Check your caster username and password.\n");
            connectionResult = 401;
        }

        myModule.socketReadAvailable(*theSocket, &availableLength); // Update availableLength
        printf("beginClient: socket now has %d bytes available\n", availableLength);
    }
    delete[] response;

    if (connectionResult != 200)
    {
        printf("beginClient: Failed to connect to %s\n", casterHost);
        closeConnection(theSocket, connectionIsOpen);
        return (false);
    }

    printf("beginClient: Connected to: %s\n", casterHost);
    lastReceivedRTCM_ms = millis(); // Reset timeout

    *connectionIsOpen = true;
    return (true);
}

// Check for the arrival of any correction data. Push it to the GNSS.
// Return false if: the connection has dropped, or if we receive no data for maxTimeBeforeHangup_ms
static bool checkConnection(int theSocket, bool connectionIsOpen)
{

    if ((theSocket >= 0) && connectionIsOpen) // Check that the connection is still open
    {
        ; // Nothing to do here. The RTCM is pushed to the GNSS by the callback.
    }
    else
    {
        printf("checkConnection: Connection dropped!\n");
        return (false); // Connection has dropped - return false
    }

    // Timeout if we don't have new data for maxTimeBeforeHangup_ms
    if ((millis() - lastReceivedRTCM_ms) > maxTimeBeforeHangup_ms)
    {
        printf("checkConnection: RTCM timeout!\n");
        return (false); // Connection has timed out - return false
    }

    return (true);
}

// Has the user pressed a key?
static bool keyPressed(void)
{
    if (consoleRead() >= 0) // Check for a new key press
    {
        consoleFlush(); // Wait for any more keystrokes to arrive, and discard them
        return (true);
    }
    return (false);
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

    // Print the dynamic IP Address (of the PDP context)
    SfeIPAddress myAddress;
    myModule.getPDPaddress(pdpCid, &myAddress);
    printf("\nMy IP Address is: %s\n", myAddress.toString().c_str());

    // Set a callback to process the socket data
    // This will push the RTCM data to the GNSS
    myModule.setSocketReadCallbackPlus(&processSocketData);

    // Set a callback to process the socket close
    myModule.setSocketCloseCallback(&processSocketClose);

    // Start the GNSS
    beginGNSS();

    myGNSS.setI2COutput(COM_TYPE_UBX | COM_TYPE_NMEA);                // Set the I2C port to output both NMEA and UBX messages
    myGNSS.setI2CInput(COM_TYPE_UBX | COM_TYPE_NMEA | COM_TYPE_RTCM3); // Be sure RTCM3 input is enabled. UBX + RTCM3 is not a valid state.

    myGNSS.setDGNSSConfiguration(SFE_UBLOX_DGNSS_MODE_FIXED); // Set the differential mode - ambiguities are fixed whenever possible

    myGNSS.setNavigationFrequency(1); // Set the navigation rate to 1Hz

    myGNSS.setMainTalkerID(SFE_UBLOX_MAIN_TALKER_ID_GP); // Change the NMEA talker ID to GP
    myGNSS.setNmeaCallbackPtr("GGA", &pushGPGGA); // Set up the callback for GPGGA
    myGNSS.setVal8(UBLOX_CFG_MSGOUT_NMEA_ID_GGA_I2C, 10); // Tell the module to output GGA every 10 seconds
    myGNSS.setAutoUBX("NAV", "PVT", true);                  // Enable automatic NAV PVT messages
    myGNSS.setAutoCallbackPtr("NAV", "PVT", &printPVTdata); // Call printPVTdata when NAV PVT arrives, so we can watch the carrier solution go to fixed

    // Use a 'state machine' to open and close the connection
    enum states
    {
        open_connection,
        check_connection_and_wait_for_keypress,
        close_connection,
        waiting_for_keypress
    };
    states state = open_connection;

    while (true)
    {
        myGNSS.checkUblox();     // Check for the arrival of new GNSS data and process it.
        myGNSS.checkCallbacks(); // Check if any GNSS callbacks are waiting to be processed.
        myModule.bufferedPoll(); // Process the Iridium 9604 URC's. This pushes the incoming RTCM data to the GNSS.

        switch (state)
        {
        case open_connection:
            printf("Connecting to the NTRIP caster...\n");
            if (beginClient((int *)&socketNum, (bool *)&connectionOpen)) // Try to open the connection to the caster
            {
                printf("Connected to the NTRIP caster! Press any key to disconnect...\n");
                state = check_connection_and_wait_for_keypress; // Move on
            }
            else
            {
                printf("Could not connect to the caster. Trying again in 5 seconds.\n");
                delay(5000);
            }
            break;

        case check_connection_and_wait_for_keypress:
            // If the connection has dropped or timed out, or if the user has pressed a key
            if ((checkConnection((int)socketNum, (bool)connectionOpen) == false) || (keyPressed()))
                state = close_connection; // Move on
            break;

        case close_connection:
            printf("Closing the connection to the NTRIP caster...\n");
            closeConnection((int *)&socketNum, (bool *)&connectionOpen);
            printf("Press any key to reconnect...\n");
            state = waiting_for_keypress; // Move on
            break;

        case waiting_for_keypress:
            // If the connection has dropped or timed out, or if the user has pressed a key
            if (keyPressed())
                state = open_connection; // Move on
            break;
        }

        delay(1);
    }
}
