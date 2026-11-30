/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * LTE-M PassThru
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * A copy of Satellite_Example9_PassThru which selects the LTE Cat M1 RAT instead of the satellite RAT, so you can
 * investigate the cellular (LTE-M) AT commands.
 *
 * This example allows you to send data directly from the Serial console to the module.
 * Characters typed in the console are relayed to the module and vice versa.
 *
 * Open the Serial Monitor and set the Baud Rate to 115200 and the line ending to Carriage Return
 *
 * Command               Response                       Description
 * AT+CGMI               u-blox / Iridium               Get manufacturer identification
 * AT+CGMM               <model ID>                     Get model identification
 * AT+CGMR               <version information>          Get revision
 * AT+USATSN             <serial number>,<SBD IMEI>     Get the satellite serial number and IMEI
 * AT+URAT?              +URAT: <RAT>                   Get the radio access technology: 7 = LTE Cat M1, 10 = Satellite
 * AT+CIMI               <IMSI>                         Get the SIM IMSI (LTE-M RAT only)
 * AT+CSQ                +CSQ: <rssi>,<qual>            Get the cellular signal quality
 * AT+CEREG?             +CEREG: <n>,<stat>             Get the EPS network registration status (1 = registered, home)
 * AT+COPS?              +COPS: <mode>,<format>,<oper>  Get the current operator
 * AT+CGDCONT?           +CGDCONT: <cid>,...            Get the PDP context definitions (APN)
 * AT+CGACT?             +CGACT: <cid>,<state>          Get the PDP context activation states
 * AT+CGPADDR=1          +CGPADDR: 1,<address>          Get the IP address of PDP context 1
 * AT+UDCONF=19          +UDCONF: 19,<cid>,<type>       Get the PDP context used by the internal TCP/IP stack
 * AT+UPING="www.google.com"                            Ping a server (the results arrive as +UUPING URCs)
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
// Usually we would tell the library which GPIO pin to use to control the module power (see below),
// but we can start the module without a power pin. It just means we need to manually
// turn the power on if required! ;-D
SFE_IRIDIUM_9604 myModule;

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// We need to tell the library what GPIO pin is connected to the module's PWR_ON pin.
// Change the pin number if required.
//SFE_IRIDIUM_9604 myModule(34);
void setup()
{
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

  myModule.enableDebugging(); // Comment this line to disable the debug messages on Serial

  // Initialize the Iridium 9604
  if (myModule.begin(moduleSerial, 115200))
  {
    Serial.println(F("Iridium 9604 connected!"));
  }
  else
  {
    Serial.println(F("Unable to communicate with the Iridium 9604."));
    Serial.println(F("Manually power-on the Iridium 9604 and try again."));
    while (1)
      ; // Loop forever on fail
  }

  // The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only one at a time.
  // This example needs the LTE Cat M1 RAT. setRAT does nothing if LTE Cat M1 is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds. The module then
  // needs a little longer to register on the network: check with AT+CEREG?)
  Serial.println(F("Selecting the LTE Cat M1 RAT..."));
  if (myModule.setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the LTE Cat M1 radio access technology! Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // begin() turns the module's command echo off (ATE0). Turn it back on, so you can see what you type: the Serial
  // Monitor does not echo your typing itself. (Type ATE0 to turn the echo off again)
  if (myModule.enableEcho(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Unable to enable the command echo (ATE1). You will not see what you type"));

  Serial.println(F("PassThru started. Type your AT commands..."));
}

void loop()
{
  if (Serial.available())
    moduleSerial.write(Serial.read());
  if (moduleSerial.available())
    Serial.write(moduleSerial.read());
}
