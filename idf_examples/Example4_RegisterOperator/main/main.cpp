/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Register with a network operator
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example4_RegisterOperator.ino
 *
 * This example scans for network operators and lets you choose which one to register with.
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

// The Mobile Network Operator profile - set in menuconfig
static const mobile_network_operator_t MOBILE_NETWORK_OPERATOR = (mobile_network_operator_t)CONFIG_EXAMPLE_MOBILE_NETWORK_OPERATOR;

static const char *MOBILE_NETWORK_STRINGS[] = {"default (Undefined/Regulatory)", "SIM ICCID", "AT&T", "Verizon",
    "Telstra", "T-Mobile US", "China Telecom", "Sprint", "Vodafone", "NTT DoCoMo", "Telus", "SoftBank",
    "Deutsche Telekom", "US Cellular", "SKT", "global (factory default)", "standard Europe",
    "standard Europe No-ePCO", "NOT RECOGNIZED"};

// Convert the operator number into an index for MOBILE_NETWORK_STRINGS
static int convertOperatorNumber(mobile_network_operator_t mno)
{
    switch ((int)mno)
    {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
        return ((int)mno);
    case 8: return 7;
    case 19: return 8;
    case 20: return 9;
    case 21: return 10;
    case 28: return 11;
    case 31: return 12;
    case 32: return 13;
    case 39: return 14;
    case 90: return 15;
    case 100: return 16;
    case 101: return 17;
    default: return 18; // NOT RECOGNIZED
    }
}

// This defines the size of the ops struct array. To narrow the operator list, set MOBILE_NETWORK_OPERATOR
// to AT&T, Verizon etc. instead of MNO_SW_DEFAULT.
#define MAX_OPERATORS 10

static struct operator_stats ops[MAX_OPERATORS];

// Print the Context IDs, Access Point Names and IP Addresses
static void printAPNs(void)
{
    printf("Context ID:\tAPN Name:\tIP Address:\n");
    for (int cid = 0; cid < IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS; cid++)
    {
        std::string apn = "";
        SfeIPAddress ip(0, 0, 0, 0);
        myModule.getAPN(cid, &apn, &ip);
        if (apn.length() > 0)
            printf("%d\t%s\t%s\n", cid, apn.c_str(), ip.toString().c_str());
    }
}

static void printInfo(void)
{
    std::string currentOperator = "";

    printf("Connection info:\n");
    printAPNs();

    if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
        printf("Operator: %s\n", currentOperator.c_str());

    printf("RSSI: %d\n\n", (int)myModule.rssi());
}

static void printOperators(struct operator_stats *ops, int operatorsAvailable)
{
    for (int i = 0; i < operatorsAvailable; i++)
    {
        printf("%d: %s (%lu) - ", i + 1, ops[i].longOp.c_str(), ops[i].numOp);
        switch (ops[i].stat)
        {
        case 0: printf("UNKNOWN"); break;
        case 1: printf("AVAILABLE"); break;
        case 2: printf("CURRENT"); break;
        case 3: printf("FORBIDDEN"); break;
        }
        switch (ops[i].act)
        {
        case 0: printf(" - GSM"); break;
        case 2: printf(" - UTRAN"); break;
        case 3: printf(" - GSM/GPRS with EDGE"); break;
        case 7: printf(" - LTE"); break; // Iridium 9604 only supports LTE
        }
        printf("\n");
    }
    printf("\n");
}

// Wait for a key press and return it
static int waitForChar(void)
{
    int c;
    while ((c = consoleRead()) < 0)
        delay(10);
    return c;
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    int opsAvailable;
    std::string currentOperator = "";
    bool newConnection = true;

    printf("Iridium 9604 Example\n");
    waitForKey();

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

    beginModule(myModule);
    selectRAT(myModule, IRIDIUM_9604_RAT_LTE_CAT_M1);
    printf("\n");

    // First check to see if we're already connected to an operator:
    if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
    {
        printf("Already connected to: %s\n", currentOperator.c_str());
        // If already connected provide the option to type y to connect to new operator
        printf("Press y to connect to a new operator, or any other key to continue.\n\n");
        if (waitForChar() != 'y')
            newConnection = false;
        else
            myModule.deregisterOperator(); // Deregister from the current operator so we can connect to a new one
        consoleFlush();
    }

    if (newConnection)
    {
        // Set MNO to either Verizon, T-Mobile, AT&T, Telstra, etc.
        // This will narrow the operator options during our scan later
        printf("Setting mobile-network operator\n");
        if (myModule.setNetworkProfile(MOBILE_NETWORK_OPERATOR))
            printf("Set mobile network operator to %s\n\n", MOBILE_NETWORK_STRINGS[convertOperatorNumber(MOBILE_NETWORK_OPERATOR)]);
        else
            freeze("Error setting MNO. Try cycling the power. Freezing...");

        // Wait for user to press button before initiating network scan.
        waitForKey("Press any key to scan for networks..");

        printf("Scanning for networks...this may take up to 3 minutes\n\n");
        // myModule.getOperators takes in a operator_stats struct pointer and max number of
        // structs to scan for, then fills up those objects with operator names and numbers
        opsAvailable = myModule.getOperators(ops, MAX_OPERATORS); // This will block for up to 3 minutes

        if (opsAvailable > 0)
        {
            // Pretty-print operators we found:
            printf("Found %d operators:\n", opsAvailable);
            printOperators(ops, opsAvailable);
            printf("%d: use automatic selection\n\n", opsAvailable + 1);

            // Wait until the user presses a key to initiate an operator connection
            printf("Press 1-%d to select an operator.\n", opsAvailable + 1);
            bool selected = false;
            while (!selected)
            {
                int selection = waitForChar() - '0';
                if ((selection >= 1) && (selection <= (opsAvailable + 1)))
                {
                    selected = true;
                    printf("Connecting to option %d\n", selection);
                    if (selection == (opsAvailable + 1))
                    {
                        if (myModule.automaticOperatorSelection() == IRIDIUM_9604_SUCCESS)
                            printf("Automatic operator selection: successful\n\n");
                        else
                            printf("Automatic operator selection: error. Reset and try again, or try another network.\n");
                    }
                    else
                    {
                        if (myModule.registerOperator(ops[selection - 1]) == IRIDIUM_9604_SUCCESS)
                            printf("Network %s registered\n\n", ops[selection - 1].longOp.c_str());
                        else
                            printf("Error connecting to operator. Reset and try again, or try another network.\n");
                    }
                }
            }
        }
        else
        {
            freeze("Did not find an operator. Double-check SIM and antenna, reset and try again, or try another network.");
        }
    }

    // At the very end print connection information
    printInfo();

    // Print any further data (URCs) from the module
    while (true)
    {
        uint8_t buf[64];
        int len = uart_read_bytes(moduleUart, buf, sizeof(buf), 0);
        if (len > 0)
        {
            fwrite(buf, 1, len, stdout);
            fflush(stdout);
        }
        delay(10);
    }
}
