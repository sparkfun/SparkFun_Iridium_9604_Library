/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Send an SBD text message
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Satellite_Example4_BasicSend.ino
 *
 * This example sends the text message "Hello, world!" using SBD. Sending messages uses credits!
 * The SBD session is non-blocking (setSBDCallback): bufferedPoll calls the callback when the session is complete.
 * Press any key to cancel the session (cancelSBDSession).
 * Based on the SparkFun IridiumSBD I2C Arduino Library example Example3_BasicSend.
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

// The SBD session callback. bufferedPoll calls this when the SBD session is complete.
// status: IRIDIUM_9604_SUCCESS, or the reason the session failed / was cancelled.
// session: the +SBDIX result (MO status, MOMSN, MT status, MTMSN, MT length, MT queued) - or nullptr if the
// module did not return a result (ERROR, timeout, or cancelled).
// The callback can call other library methods (the session is complete). Keep it short.
static void sbdCallback(IRIDIUM_9604_error_t status, const IRIDIUM_9604_sbd_session_t *session)
{
    const char *text = "";
    if (status == IRIDIUM_9604_SUCCESS)
        text = " (Success)";
    else if (status == IRIDIUM_9604_ERROR_SBD_SESSION_FAILED)
        text = " (The SBD session failed)";
    else if (status == IRIDIUM_9604_ERROR_SBD_CANCELLED)
        text = " (Cancelled)";
    else if (status == IRIDIUM_9604_ERROR_TIMEOUT)
        text = " (Timeout)";
    else if (status == IRIDIUM_9604_ERROR_ERROR)
        text = " (The module returned an error)";
    printf("\nThe SBD session is complete. Status: %d%s %s\n", (int)status, text,
           (status == IRIDIUM_9604_ERROR_ERROR) ? myModule.getLastErrorText() : "");

    if (session != nullptr)
        printf("MO status: %d (%s)  MOMSN: %d  MT status: %d  MT messages waiting: %d\n", session->moStatus,
               myModule.getSBDErrorString(session->moStatus), session->moMSN, session->mtStatus, session->mtQueued);
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    printf("This example sends one SBD message. Sending messages uses credits!\n");
    waitForKey();

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

    beginModule(myModule);
    selectRAT(myModule, IRIDIUM_9604_RAT_SATELLITE);

    myModule.setAllNMEAoutput(0, IRIDIUM_9604_NMEA_OUTPUT_DISABLED); //Disable all NMEA URCs - to avoid debug noise during the message send

    printf("Firmware Version is %s\n", myModule.getFirmwareVersion().c_str());
    printf("Satellite IMEI is %s\n", myModule.getSatelliteIMEI().c_str());

    waitForSignal();

    // Check the traffic management status (AT+SBDLOE)
    int loeStatus;
    unsigned long loeTime;
    if ((myModule.getSBDTrafficManagementStatus(&loeStatus, &loeTime) == IRIDIUM_9604_SUCCESS) && (loeStatus == 0) && (loeTime > 0))
        printf("A traffic management period is active. It ends in %lu seconds\n", loeTime);

    // Make the SBD sessions non-blocking: sendSBDText returns once the session has started.
    // bufferedPoll calls sbdCallback when the session is complete.
    myModule.setSBDCallback(&sbdCallback);

    // Send the message
    printf("Trying to send the message.  This might take several minutes.\n");
    printf("Press any key to cancel.\n");
    IRIDIUM_9604_error_t err = myModule.sendSBDText("Hello, world!");
    if (err != IRIDIUM_9604_SUCCESS)
    {
        printf("sendSBDText failed: error %d\n", (int)err);
        freeze("Done!");
    }

    // Wait for the session to complete
    unsigned long lastDot = millis();
    while (myModule.isSBDSessionInProgress())
    {
        // Check for the result of the SBD session (and process any URCs). bufferedPoll calls sbdCallback when the session is complete
        myModule.bufferedPoll();

        // We could do other things here - but no AT commands: the other library methods return IRIDIUM_9604_ERROR_SBD_BUSY

        // Print a dot every second
        if (millis() - lastDot >= 1000)
        {
            lastDot = millis();
            printf(".");
            fflush(stdout);
        }

        // Cancel the session if the user presses a key
        if (consoleRead() >= 0)
        {
            consoleFlush();
            printf("\nCancelling the SBD session...\n");
            myModule.cancelSBDSession(); // The callback is called when the module has ended the session
        }

        delay(10);
    }

    // The session is complete. The callback has been called. getLastSBDSessionStatus returns the status
    IRIDIUM_9604_error_t status = myModule.getLastSBDSessionStatus();
    if (status == IRIDIUM_9604_SUCCESS)
    {
        printf("Hey, it worked!\n");

        // Clear the Mobile Originated message buffer
        printf("Clearing the MO buffer.\n");
        err = myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear MO buffer
        if (err != IRIDIUM_9604_SUCCESS)
            printf("clearSBDBuffers failed: error %d\n", (int)err);
    }
    else if (status == IRIDIUM_9604_ERROR_SBD_SESSION_FAILED)
        printf("Try again with a better view of the sky.\n");

    printf("Done!\n");
}
