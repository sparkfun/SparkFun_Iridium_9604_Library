/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Socket ping pong - binary TCP
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example10_SocketPingPong_BinaryTCP.ino
 *
 * This example demonstrates how to transfer binary data from one Iridium 9604 (or SARA-R5) to another using TCP sockets.
 * Choose Ping or Pong, and enter the remote IP address, on the console.
 * Most mobile operators block incoming connections, so the "Pong" will usually not work. To test with one module,
 * choose "Ping" and use the TCP echo server Utils/Multi_TCP_Echo.py on your computer. See README.md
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

static const unsigned int TCP_PORT = CONFIG_EXAMPLE_TCP_PORT; // Change this in menuconfig if required

// Keep track of how many ping-pong exchanges have taken place. "Ping" closes the socket when pingCount reaches pingPongLimit.
static volatile int pingCount = 0;
static volatile int pongCount = 0;
static const int pingPongLimit = 100;

// Keep track of how long the socket has been open. "Pong" closes the socket when timeLimit (millis) is reached.
static const unsigned long timeLimit = 120000; // 120 seconds

static int socketNum; // The TCP socket number

// Print the socket parameters
static void printSocketParameters(int socket)
{
    printf("\nSocket parameters for socket: %d\n", socket);

    IRIDIUM_9604_socket_protocol_t socketType;
    myModule.querySocketType(socket, &socketType);
    printf("Socket type: %s\n", socketType == IRIDIUM_9604_TCP ? "TCP" : (socketType == IRIDIUM_9604_UDP ? "UDP" : "UNKNOWN! (Error!)"));

    int lastError;
    myModule.querySocketLastError(socket, &lastError);
    printf("Last error: %d\n", lastError);

    uint32_t bytesSent;
    myModule.querySocketTotalBytesSent(socket, &bytesSent);
    printf("Total bytes sent: %lu\n", (unsigned long)bytesSent);

    uint32_t bytesReceived;
    myModule.querySocketTotalBytesReceived(socket, &bytesReceived);
    printf("Total bytes received: %lu\n", (unsigned long)bytesReceived);

    SfeIPAddress remoteAddress;
    int remotePort;
    myModule.querySocketRemoteIPAddress(socket, &remoteAddress, &remotePort);
    printf("Remote IP Address: %s\n", remoteAddress.toString().c_str());

    IRIDIUM_9604_tcp_socket_status_t socketStatus;
    myModule.querySocketStatusTCP(socket, &socketStatus);
    static const char *statusNames[] = {"INACTIVE", "LISTEN", "SYN_SENT", "SYN_RCVD", "ESTABLISHED", "FIN_WAIT_1",
                                        "FIN_WAIT_2", "CLOSE_WAIT", "CLOSING", "LAST_ACK", "TIME_WAIT"};
    printf("Socket status (TCP sockets only): %s\n",
           ((int)socketStatus >= IRIDIUM_9604_TCP_SOCKET_STATUS_INACTIVE) && ((int)socketStatus <= IRIDIUM_9604_TCP_SOCKET_STATUS_TIME_WAIT)
               ? statusNames[(int)socketStatus - IRIDIUM_9604_TCP_SOCKET_STATUS_INACTIVE]
               : "UNKNOWN! (Error!)");

    uint32_t bytesUnack;
    myModule.querySocketOutUnackData(socket, &bytesUnack);
    printf("Unacknowledged outgoing bytes: %lu\n", (unsigned long)bytesUnack);
}

// processSocketListen is provided to the library via a callback setter -- setSocketListenCallback. (See below.)
static void processSocketListen(int listeningSocket, SfeIPAddress localIP, unsigned int listeningPort, int socket, SfeIPAddress remoteIP, unsigned int port)
{
    printf("\nSocket connection made: listeningSocket %d localIP %s listeningPort %u socket %d remoteIP %s port %u\n",
           listeningSocket, localIP.toString().c_str(), listeningPort, socket, remoteIP.toString().c_str(), port);
}

// processSocketClose is provided to the library via a callback setter -- setSocketCloseCallback. (See below.)
static void processSocketClose(int socket)
{
    printf("\nSocket %d closed!\n", socket);
}

// Ask the user for Ping or Pong. Returns true for Ping
static bool askPingOrPong(void)
{
    printf("\nDo you want to Ping or Pong? (Always start the Pong first!)\n\n");
    printf("1: Ping\n");
    printf("2: Pong\n");
    while (true)
    {
        printf("\nPlease enter the number (followed by Enter): \n");
        long selection = consoleReadInt();
        if (selection == 1)
        {
            printf("\nPing selected!\n");
            printf("The Ping will send ~%d Pings, then close the socket and end the test.\n", pingPongLimit);
            return true;
        }
        if (selection == 2)
        {
            printf("\nPong selected!\n");
            printf("The Pong will reply to Pings for %lu seconds, then close the socket and end the test.\n", timeLimit / 1000);
            return false;
        }
        printf("Invalid choice. Please try again:\n");
    }
}

// Ask the user for the IP address of the Pong
static SfeIPAddress askIPAddress(void)
{
    while (true)
    {
        printf("\nPlease enter the IP number you want to ping (nnn.nnn.nnn.nnn followed by Enter): \n");
        char buf[20];
        consoleReadLine(buf, sizeof(buf));
        unsigned int a, b, c, d;
        if ((sscanf(buf, "%u.%u.%u.%u", &a, &b, &c, &d) == 4) && (a < 256) && (b < 256) && (c < 256) && (d < 256))
        {
            SfeIPAddress theAddress(a, b, c, d);
            printf("Remote address is: %s\n", theAddress.toString().c_str());
            return theAddress;
        }
        printf("Invalid IP Address. Please try again:\n");
    }
}

// Connect to the network: check the operator and the PDP context, and print our IP address
static void connectToNetwork(void)
{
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
}


// processSocketData is provided to the library via a callback setter -- setSocketReadCallbackPlus. (See below.)
static void processSocketData(int socket, const char *theData, int dataLength, SfeIPAddress remoteAddress, int remotePort)
{
    printf("\nData received on socket %d :", socket);
    for (int i = 0; i < dataLength; i++)
        printf(" 0x%02X", (uint8_t)theData[i]);
    printf("\n");

    if ((dataLength >= 4) && (theData[0] == 0x00) && (theData[1] == 0x01) && (theData[2] == 0x02) && (theData[3] == 0x03)) // Look for the "Ping"
    {
        const char pong[] = {0x04, 0x05, 0x06, 0x07};
        myModule.socketWrite(socket, pong, 4); // Send the "Pong"
        pongCount = pongCount + 1;             // ++ on a volatile is deprecated in C++20
    }

    if ((dataLength >= 4) && (theData[0] == 0x04) && (theData[1] == 0x05) && (theData[2] == 0x06) && (theData[3] == 0x07)) // Look for the "Pong"
    {
        const char ping[] = {0x00, 0x01, 0x02, 0x03};
        myModule.socketWrite(socket, ping, 4); // Send the "Ping"
        pingCount = pingCount + 1;
    }

    printf("pingCount = %d : pongCount = %d\n", pingCount, pongCount);
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    connectToNetwork();

    // Set a callback to process the socket listen
    myModule.setSocketListenCallback(&processSocketListen);

    // Set a callback to process the socket data
    myModule.setSocketReadCallbackPlus(&processSocketData);

    // Set a callback to process the socket close
    myModule.setSocketCloseCallback(&processSocketClose);

    bool iAmPing = askPingOrPong();

    if (iAmPing) // Ping
    {
        SfeIPAddress theAddress = askIPAddress();

        // Open the socket
        socketNum = myModule.socketOpen(IRIDIUM_9604_TCP);
        if (socketNum == -1)
            freeze("socketOpen failed! Freezing...");
        printf("Using socket %d\n", socketNum);

        // Connect to the remote IP Address
        if (myModule.socketConnect(socketNum, theAddress, TCP_PORT) != IRIDIUM_9604_SUCCESS)
            freeze("socketConnect failed! Freezing...");
        printf("Socket connected!\n");

        // Send the first ping to start the ping-pong
        const char ping[] = {0x00, 0x01, 0x02, 0x03};
        myModule.socketWrite(socketNum, ping, 4); // Send the "Ping"
    }
    else // Pong
    {
        // Open the socket
        socketNum = myModule.socketOpen(IRIDIUM_9604_TCP);
        if (socketNum == -1)
            freeze("socketOpen failed! Freezing...");
        printf("Using socket %d\n", socketNum);

        // Start listening for a connection
        if (myModule.socketListen(socketNum, TCP_PORT) != IRIDIUM_9604_SUCCESS)
            freeze("socketListen failed! Freezing...");
    }

    unsigned long startTime = millis(); // Record that start time

    while (true)
    {
        myModule.bufferedPoll(); // Process the backlog (if any) and any fresh serial data

        if (iAmPing) // Ping - close the socket when we've reached pingPongLimit
        {
            if (pingCount >= pingPongLimit)
            {
                printSocketParameters(socketNum);
                myModule.socketClose(socketNum); // Close the socket - no more pings will be sent
                printf("\nTest complete: ~%d Pings sent. The socket is closed.\n", pingPongLimit);
                freeze(nullptr);
            }
        }
        else // Pong - close the socket when we've reached the timeLimit
        {
            if (millis() - startTime > timeLimit)
            {
                printSocketParameters(socketNum);
                myModule.socketClose(socketNum); // Close the socket - no more pongs will be sent
                printf("\nTest complete: %lu seconds have passed. The socket is closed.\n", timeLimit / 1000);
                freeze(nullptr);
            }
        }

        delay(1);
    }
}
