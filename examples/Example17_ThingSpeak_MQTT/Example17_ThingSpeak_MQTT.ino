/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * ThingSpeak (MQTT)
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: November 14th 2023
 *
 * This example uses the Iridium 9604's mobile data connection and MQTT to publish random temperatures on ThingSpeak.
 * It also subscribes to the same topic (channel) so you can read the data back again!
 *
 * See: https://thingspeak.com/
 *
 * And: https://uk.mathworks.com/help/thingspeak/mqtt-basics.html#responsive_offcanvas
 *
 * You will need to:
 *   Create a ThingSpeak User Account – https://thingspeak.com/login
 *   Create a new Channel by selecting Channels, My Channels, and then New Channel
 *   Note the Channel ID and copy&paste it into myChannelID below
 *   Click on the Devices drop-down at the top of the screen and select MQTT
 *   Create a new MQTT Device using "Add a new device". Give it a name
 *   Authorize the New Channel you created above, then Add Channel, then Add Device
 *   Copy the Username, Client ID and password into myUsername, myClientID and myPassword below
 * The random temperature reading will be added to the channel as "Field 1"
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

#include <IPAddress.h>

// ThingSpeak via MQTT Publish

String brokerName = "mqtt3.thingspeak.com"; // MQTT Broker

const int brokerPort = 1883; // MQTT port (TCP, no encryption)

String myUsername = "OAAxOjYHIwooJykfCiYoEx0";

String myClientID = "OAAxOjYHIwooJykfCiYoEx0";

String myPassword = "RqY/6L246tULLVWUzCqJBX/V";

String myChannelID = "1225363"; // Public View: https://thingspeak.com/channels/1225363

// Iridium 9604

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

// Connect to the Iridium 9604 using hardware Serial1
#if defined(ARDUINO_ARCH_STM32) && !defined(HAVE_HWSERIAL1)
  // STM32duino only creates the generic 'Serial' by default. Create a serial port on USART1 (default pins for your board)
  #if defined(STM32_CORE_VERSION_MAJOR) && (STM32_CORE_VERSION_MAJOR >= 3)
    Uart moduleSerialPort(USART1);           // STM32duino v3: Uart
  #else
    HardwareSerial moduleSerialPort(USART1); // STM32duino v2: HardwareSerial
  #endif
  #define moduleSerial moduleSerialPort
#else
  #define moduleSerial Serial1
#endif

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// Usually we would tell the library which GPIO pin to use to control the Iridium 9604 power (see below),
// but we can start the Iridium 9604 without a power pin. It just means we need to manually 
// turn the power on if required! ;-D
SFE_IRIDIUM_9604 myModule;

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// We need to tell the library what GPIO pin is connected to the Iridium 9604 power pin.
// If you're using the MicroMod Asset Tracker and the MicroMod Artemis Processor Board,
// the pin name is G2 which is connected to pin AD34.
// Change the pin number if required.
//SFE_IRIDIUM_9604 myModule(34);

// processMQTTcommandResult is provided to the Iridium 9604 library via a 
// callback setter -- setMQTTCommandCallback. (See the end of setup())
void processMQTTcommandResult(int command, int result)
{
  Serial.println();
  Serial.print(F("MQTT Command Result:  command: "));
  Serial.print(command);
  Serial.print(F("  result: "));
  Serial.print(result);
  if (result == 0)
    Serial.print(F(" (fail)"));
  if (result == 1)
    Serial.print(F(" (success)"));
  Serial.println();

  // Get and print the most recent MQTT protocol error
  int error_class;
  int error_code;
  myModule.getMQTTprotocolError(&error_class, &error_code);
  Serial.print(F("Most recent MQTT protocol error:  class: "));
  Serial.print(error_class);
  Serial.print(F("  code: "));
  Serial.print(error_code);
  if (error_code == 0)
    Serial.print(F(" (no error)"));
  Serial.println();
}

void setup()
{
  delay(1000);
  
  String currentOperator = "";

  Serial.begin(115200); // Start the serial console

  // On ESP32, if you need non-default serial pins, uncomment and adapt the next three lines:
  //int rxPin = 16;
  //int txPin = 17;
  //moduleSerial.begin(115200, SERIAL_8N1, rxPin, txPin);

  // Wait for user to press key to begin
  Serial.println(F("Iridium 9604 Example"));
  Serial.println(F("Press any key to begin"));
  
  while (!Serial.available()) // Wait for the user to press a key (send any serial character)
    ;
  while (Serial.available()) // Empty the serial RX buffer
    Serial.read();

  //myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on Serial

  // For the MicroMod Asset Tracker (SARA-R5), we needed to invert the power pin so it pulls high instead of low
  // Uncomment the next line if your board needs it
  //myModule.invertPowerPin(true); 

  // Initialize the Iridium 9604
  if (myModule.begin(moduleSerial, 115200) )
  {
    Serial.println(F("Iridium 9604 connected!"));
  }
  else
  {
    Serial.println(F("Unable to communicate with the Iridium 9604."));
    Serial.println(F("Manually power-on the Iridium 9604 and try again."));
    while (1) ; // Loop forever on fail
  }

  // The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only one at a time.
  // This example needs LTE Cat M1. setRAT does nothing if LTE Cat M1 is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds.)
  if (myModule.setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the LTE Cat M1 radio access technology! Freezing..."));
    while (1)
      ; // Do nothing more
  }
  Serial.println();

  // First check to see if we're connected to an operator:
  if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Connected to: "));
    Serial.println(currentOperator);
  }
  else
  {
    Serial.print(F("The Iridium 9604 is not yet connected to an operator. Please use the previous examples to connect. Or wait and retry. Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // The Iridium 9604 does not support the SARA-R5's AT+UPSD / AT+UPSDA data profiles. Its internal TCP/IP stack uses
  // the PDP (Packet Data Protocol) context set by AT+UDCONF=19 (cid 1 - the default EPS bearer), which the network
  // activates during the LTE attach. Check that PDP context is active - and activate it if it is not
  int pdpCid = 1;
  if (myModule.getDefaultPDPcontext(&pdpCid) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: getDefaultPDPcontext failed. Assuming PDP context 1"));
  bool pdpActive = false;
  if ((myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS) || !pdpActive)
  {
    Serial.print(F("Activating PDP context "));
    Serial.println(pdpCid);
    if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("activatePDPcontext failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }

  // Set up the MQTT command callback
  myModule.setMQTTCommandCallback(processMQTTcommandResult);

  // If the Arduino is reset, the 9604 keeps running - and stays logged in to the MQTT broker. While it is logged in,
  // the MQTT settings can not be changed ("+CME ERROR: operation not allowed"). So log out first.
  // (If the module is not logged in, disconnectMQTT returns an error. That is OK)
  if (myModule.disconnectMQTT() == IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Logging out of the previous MQTT session"));
    for (int i = 0; i < 200; i++) // Wait ~2 seconds for the logout result (+UUMQTTC: 0,1)
    {
      myModule.bufferedPoll();
      delay(10);
    }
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
    Serial.println(F("MQTT connect: success"));
  else
    Serial.println(F("MQTT connect: failed!"));

  // The LTE modem has difficulties subscribing/unsubscribing more than one topic at the same time.
  // We can only start one operation at a time wait for the URC and add a extra delay before we can 
  // do the next operation.
  // Wait for ~2 seconds
  for (int i = 0; i < 200; i++)
  {
    myModule.bufferedPoll(); // Keep processing data from the Iridium 9604
    delay(10);
  }

  // Subscribe to the channel topic, so we can read the data back again
  String subscribeTopic = "channels/" + myChannelID + "/subscribe/fields/field1";
  if (myModule.subscribeMQTTtopic(0, subscribeTopic) == IRIDIUM_9604_SUCCESS) // QoS = 0
    Serial.println(F("MQTT subscribe: success"));
  else
    Serial.println(F("MQTT subscribe: failed!"));

  // Wait for ~2 seconds
  for (int i = 0; i < 200; i++)
  {
    myModule.bufferedPoll(); // Keep processing data from the Iridium 9604
    delay(10);
  }
}

void loop()
{
  float temperature = ((float)random(2000,3000)) / 100.0; // Create a random temperature between 20 and 30

  // Send data using MQTT Publish
  String Topic = "channels/" + myChannelID + "/publish";
  String DataField = "field1=" + String(temperature) + "&status=MQTTPUBLISH";

  Serial.println();
  Serial.print(F("Publishing a temperature of "));
  Serial.print(String(temperature));
  Serial.println(F(" to ThingSpeak"));
        
  // Publish the text message
  myModule.mqttPublishTextMsg(Topic, DataField.c_str(), 0, true); // QoS = 0, retain = true

  // Wait for ~10 seconds
  for (int i = 0; i < 1000; i++)
  {
    myModule.bufferedPoll(); // Keep processing data from the Iridium 9604
    delay(10);
  }

  // Check for any received data
  // The MQTT API does not allow getting the size before actually reading the data.
  // So we have to allocate a big enough buffer.
  const int MQTT_MAX_MSG_SIZE = 1024;
  static uint8_t buf[MQTT_MAX_MSG_SIZE];
  String topic;
  int len = -1;
  int qos = -1;
  if (myModule.readMQTT(&qos, &topic, buf, MQTT_MAX_MSG_SIZE, &len) == IRIDIUM_9604_SUCCESS)
  {
    if (len > 0)
    {
      Serial.println();
      Serial.print(F("Subscribed MQTT data: "));
      Serial.write((const char *)buf, len);
      Serial.println();
    }
  }

  // Wait for ~10 seconds
  for (int i = 0; i < 1000; i++)
  {
    myModule.bufferedPoll(); // Keep processing data from the Iridium 9604
    delay(10);
  }
}
