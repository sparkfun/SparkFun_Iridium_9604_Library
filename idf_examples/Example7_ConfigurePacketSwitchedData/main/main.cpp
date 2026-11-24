/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Configure packet switched data
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example7_ConfigurePacketSwitchedData.ino
 *
 * This example configures and activates a packet switched data (PSD) profile and prints the IP address.
 * Note: +UPSD / +UPSDA are not documented for the 9604.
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

// processPSDAction is provided to the library via a callback setter -- setPSDActionCallback. (See below.)
static void processPSDAction(int result, SfeIPAddress ip)
{
    printf("\nPSD Action:  result: %d%s  IP Address: \"%d.%d.%d.%d\"\n", result, result == 0 ? " (success)" : "",
           ip[0], ip[1], ip[2], ip[3]);
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    waitForKey();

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

    int minCID = IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS; // Keep a record of the highest and lowest CIDs
    int maxCID = 0;

    printf("The available Context IDs are:\n");
    printf("Context ID:\tAPN Name:\tIP Address:\n");
    for (int cid = 0; cid < IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS; cid++)
    {
        std::string apn = "";
        SfeIPAddress ip(0, 0, 0, 0);
        myModule.getAPN(cid, &apn, &ip);
        if (apn.length() > 0)
            printf("%d\t%s\t%s\n", cid, apn.c_str(), ip.toString().c_str());
        if (cid < minCID)
            minCID = cid; // Record the lowest CID
        if (cid > maxCID)
            maxCID = cid; // Record the highest CID
    }
    printf("\n");

    printf("Which Context ID do you want to use for your Packet Switched Data connection?\n");
    int selection = -1;
    while (selection < 0)
    {
        printf("Please enter the number (followed by Enter): \n");
        long value = consoleReadInt();
        if ((value >= minCID) && (value <= maxCID))
        {
            selection = (int)value;
            printf("Using CID: %d\n", selection);
        }
        else
            printf("Invalid CID. Please try again:\n");
    }

    // Deactivate the profile
    if (myModule.performPDPaction(0, IRIDIUM_9604_PSD_ACTION_DEACTIVATE) != IRIDIUM_9604_SUCCESS)
        printf("Warning: performPDPaction (deactivate profile) failed. Probably because no profile was active.\n");

    // Map PSD profile 0 to the selected CID
    if (myModule.setPDPconfiguration(0, IRIDIUM_9604_PSD_CONFIG_PARAM_MAP_TO_CID, selection) != IRIDIUM_9604_SUCCESS)
        freeze("setPDPconfiguration (map to CID) failed! Freezing...");

    // Set the protocol type - this needs to match the defined IP type for the CID (as opposed to what was granted by the network)
    if (myModule.setPDPconfiguration(0, IRIDIUM_9604_PSD_CONFIG_PARAM_PROTOCOL, IRIDIUM_9604_PSD_PROTOCOL_IPV4V6_V4_PREF) != IRIDIUM_9604_SUCCESS)
        freeze("setPDPconfiguration (set protocol type) failed! Freezing...");

    // Set a callback to process the results of the PSD Action
    myModule.setPSDActionCallback(&processPSDAction);

    // Activate the profile
    if (myModule.performPDPaction(0, IRIDIUM_9604_PSD_ACTION_ACTIVATE) != IRIDIUM_9604_SUCCESS)
        freeze("performPDPaction (activate profile) failed! Freezing...");

    for (int i = 0; i < 100; i++) // Wait for up to a second for the PSD Action URC to arrive
    {
        myModule.poll(); // Keep processing data from the Iridium 9604 so we can process the PSD Action
        delay(10);
    }

    // Save the profile to NVM - so we can load it again in the later examples
    if (myModule.performPDPaction(0, IRIDIUM_9604_PSD_ACTION_STORE) != IRIDIUM_9604_SUCCESS)
        freeze("performPDPaction (save to NVM) failed! Freezing...");

    while (true)
    {
        myModule.poll(); // Keep processing data from the Iridium 9604 so we can process URCs from the PSD Action
        delay(10);
    }
}
