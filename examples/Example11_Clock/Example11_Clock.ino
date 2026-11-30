/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Clock
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: January 3rd 2022
 *
 * This example demonstrates how to use the clock function to read the time from the Iridium 9604.
 *
 * Note: the clock will be set to network time only if your network supports NITZ (Network Identity and Time Zone)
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

  // Make sure automatic time zone updates are enabled
  if (myModule.autoTimeZone(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Enable autoTimeZone failed!"));

  // Read and print the clock as a String
  String theTime = myModule.clock();
  Serial.println(theTime);

  // Read and print the hour, minute, etc. separately
  uint8_t year, month, day, hour, minute, second;
  int8_t timeZone;
  if (myModule.clock( &year, &month, &day, &hour, &minute, &second, &timeZone ) == IRIDIUM_9604_SUCCESS)
    // Note: not all Arduino boards implement printf correctly. The formatting may not be correct on some boards.
    // Note: the timeZone is defined in 15 minute increments, not hours. -28 indicates the time zone is 7 hours behind UTC/GMT.
  {
    // Note: not all platforms support Serial.printf. Use snprintf and Serial.println instead
    char buf[48];
    snprintf(buf, sizeof(buf), "%02d/%02d/%02d %02d:%02d:%02d %+d", (int)year, (int)month, (int)day, (int)hour, (int)minute, (int)second, (int)timeZone);
    Serial.println(buf);
  }

}

void loop()
{
  // Nothing to do here
}
