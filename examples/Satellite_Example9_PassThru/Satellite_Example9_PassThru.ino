/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite PassThru
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example9_PassThru example by Mikal Hart and Paul Clark.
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
 * AT+CIER=1,1,1,0,0     +CIEV:0,<rssi> etc.            Enable the signal quality and service availability URCs
 *
 * To send a Mobile Originated text message and check for a new Mobile Terminated message:
 * AT+SBDW=10,"54657374696E67313233"  Write a message to the MO buffer: "Testing123" HEX encoded
 * AT+SBDSX                           Read the MO and MT buffer status (MO flag should be '1')
 * AT+SBDIX                           Initiate an SBD session (wait for it to complete - could take several minutes!)
 * AT+SBDSX                           Read the MO and MT buffer status (MO flag should still be '1';
 *                                    MT flag will be '1' if a new message was received)
 * AT+SBDD=0                          Clear the MO buffer
 * AT+SBDR                            Read the received message (if there was one) - HEX encoded
 * AT+SBDD=1                          Clear the MT buffer
 * AT+SBDSX                           Read the MO and MT buffer status (Both MO and MT flags should be '0')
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
  // This example needs the satellite RAT. setRAT does nothing if satellite is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds.)
  Serial.println(F("Selecting the satellite RAT..."));
  if (myModule.setRAT(IRIDIUM_9604_RAT_SATELLITE) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the satellite radio access technology! Freezing..."));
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
