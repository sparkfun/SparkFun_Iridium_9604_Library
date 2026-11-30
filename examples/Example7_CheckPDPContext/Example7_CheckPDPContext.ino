/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Check the PDP context
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: November 18th 2020
 *
 * This example demonstrates how to check the PDP (Packet Data Protocol) context - the cellular data connection - on the
 * Iridium 9604.
 *
 * The earlier examples let you configure the network profile and select an operator.
 * The default APN - defined in your SIM - is allocated to "Context ID 1".
 *
 * The SARA-R5 version of this example configured a u-blox data profile (AT+UPSD), mapped it to the chosen Context ID,
 * activated it (AT+UPSDA) and saved it to NVM for the later examples. The Iridium 9604 does not support those data
 * profiles: AT+UPSD, AT+UPSDA and AT+UPSND return errors. Instead, the 9604's internal TCP/IP stack (sockets, ping,
 * DNS, HTTP, MQTT) uses the PDP context set by AT+UDCONF=19 - factory value: cid 1, the default EPS bearer - which the
 * network activates during the LTE attach. This example:
 *   lists the defined PDP contexts (APN and IP address);
 *   reads the context used by the internal TCP/IP stack (AT+UDCONF=19);
 *   checks that context is active (AT+CGACT?) - and activates it (AT+CGACT=1,<cid>) if it is not;
 *   prints its IP address (AT+CGPADDR).
 * The later examples do the same check, so there is nothing to save.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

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

void setup()
{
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

  Serial.println(F("The defined Context IDs are:"));
  Serial.println(F("Context ID:\tAPN Name:\tIP Address:"));
  for (int cid = 0; cid < IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS; cid++)
  {
    String apn = "";
    IPAddress ip(0, 0, 0, 0);
    myModule.getAPN(cid, &apn, &ip);
    if (apn.length() > 0)
    {
      Serial.print(cid);
      Serial.print(F("\t"));
      Serial.print(apn);
      Serial.print(F("\t"));
      Serial.println(ip);
    }
  }
  Serial.println();

  // Read the PDP context used by the internal TCP/IP stack (AT+UDCONF=19). The factory value is 1.
  // (It can be changed with AT+UDCONF=19,<cid>,<preferred_protocol_type> - then reboot the module)
  int pdpCid = 1;
  int preferredProtocol = 0;
  if (myModule.getDefaultPDPcontext(&pdpCid, &preferredProtocol) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("The internal TCP/IP stack uses Context ID "));
    Serial.print(pdpCid);
    Serial.println(preferredProtocol == 0 ? F(" (preferred protocol: IPv4)") : F(" (preferred protocol: IPv6)"));
  }
  else
    Serial.println(F("Warning: getDefaultPDPcontext failed. Assuming Context ID 1"));

  // Check the context is active (AT+CGACT?). The network activates the default EPS bearer during the LTE attach
  bool pdpActive = false;
  if (myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: getPDPcontextState failed"));
  if (pdpActive)
    Serial.println(F("The context is active"));
  else
  {
    Serial.println(F("The context is not active. Activating it..."));
    if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("activatePDPcontext failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }

  // Print the IP address of the context (AT+CGPADDR)
  IPAddress myAddress(0, 0, 0, 0);
  if (myModule.getPDPaddress(pdpCid, &myAddress) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("My IP Address is: "));
    Serial.println(myAddress);
  }
  else
    Serial.println(F("getPDPaddress failed!"));

  Serial.println();
  Serial.println(F("All set. Go to the next example!"));
}

void loop()
{
  // Nothing to do here
}
