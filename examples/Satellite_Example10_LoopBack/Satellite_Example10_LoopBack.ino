/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite LoopBack
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example10_LoopBack example by Mikal Hart and Paul Clark.
 *
 * This example demonstrates how to forward a message to another RockBLOCK via the Rock7 RockBLOCK
 * Gateway. The message is looped back to your RockBLOCK by prefixing the message with "RB" and the
 * RockBLOCK serial number of your transceiver padded out to seven digits.
 *
 * Change ROCKBLOCK_SERIAL_NUMBER to the serial number of your RockBLOCK. (This is the RockBLOCK
 * serial number - printed on the RockBLOCK - not the IMEI.)
 *
 * Open the Serial Monitor and set the Baud Rate to 115200 and the line ending to Carriage Return.
 * Type a message and press Enter to send it.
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

#define ROCKBLOCK_SERIAL_NUMBER 12345 // Change this to the serial number of your RockBLOCK

String inputString = "";     // a String to hold incoming data
bool stringComplete = false; // whether the string is complete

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

  // On the 9604 firmware 07.01, AT+SBDD (clear the SBD buffers) fails. Allow clearSBDBuffers to reboot the module instead
  myModule.enableSBDClearByReset();

  inputString.reserve(200); // reserve 200 bytes for the inputString

  Serial.println(F("Enter the message you would like to send, and press Enter:"));
}

void loop()
{
  // Collect the message from the Serial console
  while (Serial.available() && !stringComplete)
  {
    char inChar = (char)Serial.read();
    if ((inChar == '\r') || (inChar == '\n'))
    {
      if (inputString.length() > 0)
        stringComplete = true;
    }
    else
      inputString += inChar;
  }

  if (stringComplete)
  {
    char outBuffer[220];
    snprintf(outBuffer, sizeof(outBuffer), "RB%07d%s", ROCKBLOCK_SERIAL_NUMBER, inputString.c_str());

    Serial.print(F("Transmitting message '"));
    Serial.print(outBuffer);
    Serial.println(F("'"));

    uint8_t buffer[IRIDIUM_9604_SBD_MAX_MT_LENGTH];
    size_t bufferSize = sizeof(buffer);
    IRIDIUM_9604_error_t err = myModule.sendReceiveSBDText(outBuffer, buffer, &bufferSize);
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("sendReceiveSBDText failed: error "));
      Serial.println(err);
    }
    else
    {
      Serial.println(F("Message sent!"));
      if (bufferSize > 0)
      {
        Serial.print(F("Message received: "));
        Serial.write(buffer, bufferSize);
        Serial.println();
      }
      Serial.print(F("Messages remaining to be retrieved: "));
      Serial.println(myModule.getWaitingMessageCount());
    }

    myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear the MO buffer

    inputString = "";
    stringComplete = false;
    Serial.println(F("Enter the message you would like to send, and press Enter:"));
  }

  // Check for (looped back) messages every 60 seconds
  static unsigned long lastCheck = millis();
  if (millis() - lastCheck > 60000UL)
  {
    lastCheck = millis();
    if (myModule.getWaitingMessageCount() > 0)
    {
      uint8_t buffer[IRIDIUM_9604_SBD_MAX_MT_LENGTH];
      size_t bufferSize = sizeof(buffer);
      if ((myModule.sendReceiveSBDText(NULL, buffer, &bufferSize) == IRIDIUM_9604_SUCCESS) && (bufferSize > 0))
      {
        Serial.print(F("Message received: "));
        Serial.write(buffer, bufferSize);
        Serial.println();
      }
    }
  }
}
