/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Send data to ThingSpeak via MQTT
 * By: Paul Clark
 * SparkFun Electronics
 *
 * ESP-IDF version of the Arduino example Example17_ThingSpeak_MQTT.ino
 *
 * This example publishes a value to ThingSpeak using MQTT.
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

#include "esp_random.h"

static SFE_IRIDIUM_9604 myModule(CONFIG_EXAMPLE_PWR_ON_GPIO);

// ThingSpeak: create a channel and an MQTT device, then copy the credentials into menuconfig.
// See: https://thingspeak.com/ and https://uk.mathworks.com/help/thingspeak/mqtt-basics.html
static const char *brokerName = "mqtt3.thingspeak.com"; // MQTT Broker
static const int brokerPort = 1883;                     // MQTT port (TCP, no encryption)
static const char *myUsername = CONFIG_EXAMPLE_MQTT_USERNAME;
static const char *myClientID = CONFIG_EXAMPLE_MQTT_CLIENT_ID;
static const char *myPassword = CONFIG_EXAMPLE_MQTT_PASSWORD;
static const char *myChannelID = CONFIG_EXAMPLE_MQTT_CHANNEL_ID; // Public View: https://thingspeak.com/channels/1225363

// processMQTTcommandResult is provided to the library via a callback setter -- setMQTTCommandCallback. (See below.)
static void processMQTTcommandResult(int command, int result)
{
    printf("\nMQTT Command Result:  command: %d  result: %d%s\n", command, result, result == 0 ? " (fail)" : (result == 1 ? " (success)" : ""));

    // Get and print the most recent MQTT protocol error
    int error_class;
    int error_code;
    myModule.getMQTTprotocolError(&error_class, &error_code);
    printf("Most recent MQTT protocol error:  class: %d  code: %d%s\n", error_class, error_code, error_code == 0 ? " (no error)" : "");
}

// Keep processing data from the Iridium 9604 for a while
static void pollFor(int tenMillis)
{
    for (int i = 0; i < tenMillis; i++)
    {
        myModule.bufferedPoll();
        delay(10);
    }
}

static uint8_t buf[1024];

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

    // Set up the MQTT command callback
    myModule.setMQTTCommandCallback(processMQTTcommandResult);

    // If the ESP32 is reset, the 9604 keeps running - and stays logged in to the MQTT broker. While it is logged in,
    // the MQTT settings can not be changed ("+CME ERROR: operation not allowed"). So log out first.
    // (If the module is not logged in, disconnectMQTT returns an error. That is OK)
    if (myModule.disconnectMQTT() == IRIDIUM_9604_SUCCESS)
    {
        printf("Logging out of the previous MQTT session\n");
        pollFor(200); // Wait ~2 seconds for the logout result (+UUMQTTC: 0,1)
    }

    // Disable the security profile
    myModule.setMQTTsecure(false);

    // Set Client ID
    myModule.setMQTTclientId(myClientID);

    // Set the broker name and port
    myModule.setMQTTserver(brokerName, brokerPort);

    // Set the user name and password
    myModule.setMQTTcredentials(myUsername, myPassword);

    // Connect
    if (myModule.connectMQTT() == IRIDIUM_9604_SUCCESS)
        printf("MQTT connect: success\n");
    else
        printf("MQTT connect: failed!\n");

    // The LTE modem has its own asynchronous state machine. Wait for the connection to complete
    pollFor(200);

    // Subscribe to the channel topic, so we can read the data back again
    std::string subscribeTopic = std::string("channels/") + myChannelID + "/subscribe/fields/field1";
    if (myModule.subscribeMQTTtopic(0, subscribeTopic) == IRIDIUM_9604_SUCCESS) // QoS = 0
        printf("MQTT subscribe: success\n");
    else
        printf("MQTT subscribe: failed!\n");

    pollFor(200);

    while (true)
    {
        float temperature = ((float)(2000 + (esp_random() % 1000))) / 100.0f; // Create a random temperature between 20 and 30

        // Send data using MQTT Publish
        std::string Topic = std::string("channels/") + myChannelID + "/publish";
        char DataField[64];
        snprintf(DataField, sizeof(DataField), "field1=%.2f&status=MQTTPUBLISH", temperature);

        printf("\nPublishing a temperature of %.2f to ThingSpeak\n", temperature);

        // Publish the text message
        myModule.mqttPublishTextMsg(Topic, DataField, 0, true); // QoS = 0, retain = true

        // Wait for 10 seconds
        pollFor(1000);

        // Check for any subscribed messages
        std::string topic;
        int len = -1;
        int qos = -1;
        if (myModule.readMQTT(&qos, &topic, buf, sizeof(buf), &len) == IRIDIUM_9604_SUCCESS)
        {
            if (len > 0)
            {
                printf("\nSubscribed MQTT data: ");
                fwrite(buf, 1, len, stdout);
                printf("\n");
            }
        }

        // Wait for 10 seconds
        pollFor(1000);
    }
}
