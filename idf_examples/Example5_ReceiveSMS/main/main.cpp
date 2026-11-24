/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Receive SMS messages
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example5_ReceiveSMS.ino
 *
 * This example prints all new SMS messages, checking for new messages every 5 seconds.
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

// Wait for a character from the console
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

    bool printReadMessages = true; // Print all messages once. Then only print new messages. Unless a message is deleted.
    int previousUsed = -1;         // Store the previous number of used memory locations

    while (true)
    {
        int used;
        int total;

        // Read the number of used and total messages
        if (myModule.getPreferredMessageStorage(&used, &total) != IRIDIUM_9604_SUCCESS)
        {
            printf("An error occurred when trying to read ME memory!\n");
        }
        else
        {
            if ((used != previousUsed) || printReadMessages) // Has a new message arrived? Or was the delete menu opened?
            {
                printf("\nNumber of used memory locations: %d\n", used);
                printf("Total number of memory locations: %d\n\n", total);

                int memoryLocation = 1;
                int foundMessages = 0;
                // Keep reading until we find all the messages or we reach the end of the memory
                while ((foundMessages < used) && (memoryLocation <= total))
                {
                    std::string unread = "";
                    std::string from = "";
                    std::string dateTime = "";
                    std::string message = "";
                    // Read the message from this location. Reading from empty message locations returns an ERROR
                    // unread can be: "REC UNREAD", "REC READ", "STO UNSENT", "STO SENT"
                    // If the location is empty, readSMSmessage will return an IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE
                    if (myModule.readSMSmessage(memoryLocation, &unread, &from, &dateTime, &message) == IRIDIUM_9604_SUCCESS)
                    {
                        if (printReadMessages || (unread == "REC UNREAD"))
                        {
                            printf("Message location: %d\n", memoryLocation);
                            printf("Status: %s\n", unread.c_str());
                            printf("Originator: %s\n", from.c_str());
                            printf("Date and time: %s\n", dateTime.c_str());
                            printf("%s\n\n", message.c_str());
                        }
                        foundMessages++; // We found a message
                    }
                    memoryLocation++; // Move on to the next memory location
                }

                printReadMessages = false;
                previousUsed = used; // Update previousUsed

                printf("Waiting for a new message...\n\n");
                printf("Hit any key to delete a message...\n\n");
            }
        }

        int delayCount = 0;
        while (delayCount < 500)
        {
            delay(10); // Delay for five seconds, unless the user presses a key
            delayCount++;

            if (consoleRead() >= 0)
            {
                printf("To delete a single message:                        enter its location followed by Enter\n");
                printf("To delete all read messages:                       enter r followed by Enter\n");
                printf("To delete all read and sent messages:              enter s followed by Enter\n");
                printf("To delete all read, sent and unsent messages:      enter u followed by Enter\n");
                printf("To delete all messages, including unread messages: enter a followed by Enter\n");
                printf("To exit:                                           press Enter\n");
                consoleFlush(); // Discard the character(s) that opened the menu
                int location = 0;
                bool selected = false;
                while (!selected)
                {
                    int c = waitForChar(); // Wait for a character to arrive
                    if ((c == '\n') || (c == '\r')) // Is it a CR or LF?
                    {
                        IRIDIUM_9604_error_t err = IRIDIUM_9604_ERROR_ERROR;
                        const char *what = nullptr;
                        if ((location >= 1) && (location <= total)) // Delete a single message at location
                        {
                            err = myModule.deleteSMSmessage(location);
                            what = "Message";
                        }
                        else if (location == 1001) // r
                        {
                            err = myModule.deleteReadSMSmessages();
                            what = "Read messages";
                        }
                        else if (location == 1002) // s
                        {
                            err = myModule.deleteReadSentSMSmessages();
                            what = "Read and sent messages";
                        }
                        else if (location == 1003) // u
                        {
                            err = myModule.deleteReadSentUnsentSMSmessages();
                            what = "Read, sent and unsent messages";
                        }
                        else if (location == 1004) // a
                        {
                            err = myModule.deleteAllSMSmessages();
                            what = "All messages";
                        }

                        if (what == nullptr)
                            printf("\nExit...\n\n");
                        else if (err == IRIDIUM_9604_SUCCESS)
                        {
                            printf("\n%s deleted!\n\n", what);
                            printReadMessages = true;
                        }
                        else
                            printf("\nNot deleted!\n\n");
                        selected = true;
                        consoleFlush();
                    }
                    else if ((c >= '0') && (c <= '9'))
                    {
                        location *= 10;      // Multiply by 10
                        location += c - '0'; // Add the digit
                    }
                    else if (c == 'r')
                        location = 1001;
                    else if (c == 's')
                        location = 1002;
                    else if (c == 'u')
                        location = 1003;
                    else if (c == 'a')
                        location = 1004;
                }
                delayCount = 500;
            }
        }
    }
}
