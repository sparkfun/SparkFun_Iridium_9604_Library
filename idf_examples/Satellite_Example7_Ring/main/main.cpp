/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Wait for ring alerts
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Satellite_Example7_Ring.ino
 *
 * This example waits for an SBD ring alert and then reads the incoming message.
 * Based on the SparkFun IridiumSBD I2C Arduino Library example Example9_Ring.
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

// Wait for the +CIEV signal quality indication
static int waitForSignal(void)
{
    printf("Waiting for the satellite signal quality...\n");
    int signalQuality = myModule.waitForSatelliteSignalQuality(60000); // Wait for up to 60 seconds
    if (signalQuality < 0)
        printf("Signal quality not received - the module may not have acquired the ring channel yet.\n");
    else
        printf("On a scale of 0 to 5, signal quality is currently %d.\n", signalQuality);
    return signalQuality;
}

static uint8_t mtBuffer[IRIDIUM_9604_SBD_MAX_MT_LENGTH];

extern "C" void app_main(void)
{
    printf("Iridium 9604 Example\n");
    waitForKey();

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

    beginModule(myModule);
    selectRAT(myModule, IRIDIUM_9604_RAT_SATELLITE);

    // On the 9604 firmware 07.01, AT+SBDD (clear the SBD buffers) fails. Allow clearSBDBuffers to reboot the module instead
    myModule.enableSBDClearByReset();

    waitForSignal();
    printf("Network is %savailable!\n", myModule.isSatelliteServiceAvailable() != 1 ? "NOT " : "");

    // An extended SBD session (+SBDIX) registers the module for ring alerts
    printf("Registering for ring alerts (mailbox check). This might take several minutes.\n");
    size_t bufferSize = sizeof(mtBuffer);
    IRIDIUM_9604_error_t err = myModule.sendReceiveSBDText(NULL, mtBuffer, &bufferSize);
    if (err != IRIDIUM_9604_SUCCESS)
        printf("Mailbox check failed: error %d\n", (int)err);

    printf("Begin waiting for RING...\n");

    while (true)
    {
        delay(5000UL); // Go round the loop no more than once every 5 seconds

        myModule.bufferedPoll(); // Process any URCs

        bool ring = myModule.hasRingAlert(); // Check the ring alert flag (AT+SBDSX)
        if (ring || myModule.getWaitingMessageCount() > 0 || err != IRIDIUM_9604_SUCCESS)
        {
            if (ring)
                printf("RING alert! Let's try to read the incoming message.\n");
            else if (myModule.getWaitingMessageCount() > 0)
                printf("Waiting messages available.  Let's try to read them.\n");
            else
                printf("Let's try again.\n");

            printf("Clearing the MO buffer (just in case).\n");
            err = myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear MO buffer
            if (err != IRIDIUM_9604_SUCCESS)
            {
                printf("clearSBDBuffers failed: error %d\n", (int)err);
                continue;
            }

            // Start an extended SBD session. Use +SBDIXA if we are answering a ring alert
            IRIDIUM_9604_sbd_session_t session;
            err = myModule.sbdSessionExtended(&session, ring);
            if (err != IRIDIUM_9604_SUCCESS)
            {
                printf("sbdSessionExtended failed: error %d\n", (int)err);
                continue;
            }

            int moStatus = abs(session.moStatus);
            if (moStatus > 4)
            {
                printf("The SBD session failed: %s\n", myModule.getSBDErrorString(session.moStatus));
                err = IRIDIUM_9604_ERROR_SBD_SESSION_FAILED;
                continue;
            }

            if (session.mtStatus == 1) // Message received
            {
                bufferSize = 0;
                err = myModule.readSBDData(mtBuffer, sizeof(mtBuffer), &bufferSize);
                if (err != IRIDIUM_9604_SUCCESS)
                {
                    printf("readSBDData failed: error %d\n", (int)err);
                    continue;
                }
                printf("Message received!\n");
                printf("Inbound message size is %u\n", (unsigned)bufferSize);
                printHexAndText(mtBuffer, bufferSize);
            }
            else if (session.mtStatus == 0)
                printf("No message waiting.\n");
            else
                printf("An error occurred while attempting to receive the message.\n");

            printf("Messages remaining to be retrieved: %d\n\n", myModule.getWaitingMessageCount());
        }
    }
}
