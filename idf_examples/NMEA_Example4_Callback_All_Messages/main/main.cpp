/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NMEA callback - all 13 messages
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example NMEA_Example4_Callback_All_Messages.ino
 *
 * This example enables all 13 NMEA messages supported by AT+UGNMEA (DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST,
 * GSV, RMC, VLW, VTG and ZDA) as +UUGNMEA URCs and prints some of the fields of each with one callback.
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

static nmeaMessage *cbMsg; // The message being printed by printNMEAdata

// Print a field from the message being processed by the callback
static void pf(const char *label, const char *fieldName)
{
    printf("%s%s", label, myModule.getNmeaMessageFieldCallback(cbMsg, fieldName).c_str());
}

// Callback: printNMEAdata will be called when any enabled NMEA message arrives.
static void printNMEAdata(nmeaCallbackDataCommon_t *theData)
{
    cbMsg = myModule.getNmeaMessagePtr(theData);

    // Print the message ID and the Talker ID + message ID - e.g. "GGA: GNGGA"
    std::string xxField = std::string("xx") + theData->msgId;
    printf("\n%s: ", theData->msgId);
    pf("", xxField.c_str());

    // Print some of the fields from each message
    if ((strcmp(theData->msgId, "GGA") == 0) || (strcmp(theData->msgId, "GNS") == 0))
    {
        pf(" time: ", "time");
        pf(" lat: ", "lat");
        pf("", "NS");
        pf(" lon: ", "lon");
        pf("", "EW");
        pf(" numSV: ", "numSV");
        pf(" alt: ", "alt");
    }
    else if ((strcmp(theData->msgId, "RMC") == 0) || (strcmp(theData->msgId, "GLL") == 0))
    {
        pf(" time: ", "time");
        pf(" status: ", "status");
        pf(" posMode: ", "posMode");
    }
    else if (strcmp(theData->msgId, "GSA") == 0)
    {
        pf(" navMode: ", "navMode");
        pf(" PDOP: ", "PDOP");
        printf(" svids:");
        for (int i = 1; i <= 12; i++) // GSA always has 12 svid fields: svid1 to svid12. Unused fields are empty
        {
            std::string svidField = std::string("svid") + std::to_string(i);
            std::string svid = myModule.getNmeaMessageFieldCallback(cbMsg, svidField.c_str());
            if (svid.length() > 0)
                printf(" %s", svid.c_str());
        }
    }
    else if (strcmp(theData->msgId, "GSV") == 0)
    {
        pf(" msgNum: ", "msgNum");
        pf(" of ", "numMsg");
        pf(" numSV: ", "numSV");
    }
    else if (strcmp(theData->msgId, "GRS") == 0)
    {
        pf(" residual1: ", "residual1");
    }
    else if (strcmp(theData->msgId, "GST") == 0)
    {
        pf(" rangeRms: ", "rangeRms");
        pf(" stdLat: ", "stdLat");
    }
    else if (strcmp(theData->msgId, "GBS") == 0)
    {
        pf(" errLat: ", "errLat");
        pf(" errLon: ", "errLon");
    }
    else if (strcmp(theData->msgId, "VTG") == 0)
    {
        pf(" cogt: ", "cogt");
        pf(" sogk: ", "sogk");
    }
    else if (strcmp(theData->msgId, "VLW") == 0)
    {
        pf(" tgd: ", "tgd");
        pf(" gd: ", "gd");
    }
    else if (strcmp(theData->msgId, "ZDA") == 0)
    {
        pf(" time: ", "time");
        pf(" date: ", "day");
        pf("/", "month");
        pf("/", "year");
    }
    else if (strcmp(theData->msgId, "DTM") == 0)
    {
        pf(" datum: ", "datum");
    }
    printf("\n");
}

extern "C" void app_main(void)
{
    // Give the native USB serial port time to (re)connect, so the console does not miss the first messages
    vTaskDelay(pdMS_TO_TICKS(1000));

    printf("Iridium 9604 Example\n");
    waitForKey();

    // myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on the console

    beginModule(myModule);

    // Turn the GNSS on. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS).
    // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
    // gpsPower does nothing if the GNSS is already on.
    if (myModule.gpsPower(true) != IRIDIUM_9604_SUCCESS)
        printf("gpsPower failed! Continuing anyway...\n");

    // Enable all 13 NMEA messages as +UUGNMEA URCs, once per second (AT+UGNMEA="xxx",1,2 for each)
    if (myModule.setAllNMEAoutput(1, IRIDIUM_9604_NMEA_OUTPUT_URC) != IRIDIUM_9604_SUCCESS)
        printf("setAllNMEAoutput failed! (Some messages may not be enabled)\n");

    // Use the same callback for all messages
    for (int i = 0; i < IRIDIUM_9604_NUM_NMEA_MESSAGES; i++)
    {
        if (!myModule.setNmeaCallbackPtr(IRIDIUM_9604_NMEA_MESSAGES[i], &printNMEAdata))
            printf("setNmeaCallbackPtr failed for %s\n", IRIDIUM_9604_NMEA_MESSAGES[i]);
    }

    while (true)
    {
        myModule.bufferedPoll(); // Process the +UUGNMEA URCs. bufferedPoll calls checkCallbacks to call the callback(s)
        delay(5);
    }
}
