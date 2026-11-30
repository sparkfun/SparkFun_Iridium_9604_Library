/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Receive SMS
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: November 18th 2020
 *
 * This example demonstrates how to receive SMS messages using the Iridium 9604.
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

  while (Serial.available()) // Empty the serial RX buffer
    Serial.read();
}

void loop()
{
  static bool printReadMessages = true; // Print all messages once. Then only print new messages. Unless a message is deleted.
  static int previousUsed = -1; // Store the previous number of used memory locations
  
  // Read the number of used and total messages
  int used;
  int total;
  if (myModule.getPreferredMessageStorage(&used, &total) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("An error occurred when trying to read ME memory!"));
  }
  else
  {
    if ((used != previousUsed) || printReadMessages) // Has a new message arrived? Or was the delete menu opened?
    {
      Serial.print(F("\r\nNumber of used memory locations: "));
      Serial.println(used);
      Serial.print(F("Total number of memory locations: "));
      Serial.println(total);
      Serial.println();

      int memoryLocation = 1;
      int foundMessages = 0;
      // Keep reading until we find all the messages or we reach the end of the memory
      while ((foundMessages < used) && (memoryLocation <= total))
      {
        String unread = "";
        String from = "";
        String dateTime = "";
        String message = "";
        // Read the message from this location. Reading from empty message locations returns an ERROR
        // unread can be: "REC UNREAD", "REC READ", "STO UNSENT", "STO SENT"
        // If the location is empty, readSMSmessage will return a IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE
        if (myModule.readSMSmessage(memoryLocation, &unread, &from, &dateTime, &message) == IRIDIUM_9604_SUCCESS)
        {
          if (printReadMessages || (unread == "REC UNREAD")) 
          {
            Serial.print(F("Message location: "));
            Serial.println(memoryLocation);
            Serial.print(F("Status: "));
            Serial.println(unread);
            Serial.print(F("Originator: "));
            Serial.println(from);
            Serial.print(F("Date and time: "));
            Serial.println(dateTime);
            Serial.println(message);
            Serial.println();
          }
          foundMessages++; // We found a message
        }
        memoryLocation++; // Move on to the next memory location
      }

      printReadMessages = false;
      previousUsed = used; // Update previousUsed

      Serial.println(F("Waiting for a new message..."));
      Serial.println();
      Serial.println(F("Hit any key to delete a message..."));
      Serial.println();
    }
  }

  int delayCount = 0;
  while (delayCount < 5000)
  {
    delay(1); // Delay for five seconds, unless the user presses a key
    delayCount++;

    if (Serial.available())
    {
      Serial.println(F("To delete a single message:                        enter its location followed by CR / Carriage Return"));
      Serial.println(F("To delete all read messages:                       enter r followed by CR / Carriage Return"));
      Serial.println(F("To delete all read and sent messages:              enter s followed by CR / Carriage Return"));
      Serial.println(F("To delete all read, sent and unsent messages:      enter u followed by CR / Carriage Return"));
      Serial.println(F("To delete all messages, including unread messages: enter a followed by CR / Carriage Return"));
      Serial.println(F("To exit:                                           enter CR / Carriage Return"));

      Serial.read(); // Read and discard the char that opened the menu

      int location = 0;
      bool selected = false;
      while (!selected)
      {
        while (!Serial.available()) ; // Wait for a character to arrive
        char c = Serial.read(); // Read it
        if (c == '\r') // Is it a CR?
        {
          if ((location >= 1) && (location <= total)) // Delete a single message at location
          {
            if (myModule.deleteSMSmessage(location) == IRIDIUM_9604_SUCCESS)
            {
              Serial.println(F("\r\nMessage deleted!\r\n"));
              printReadMessages = true;
            }
            else
            {
              Serial.println(F("\r\nMessage not deleted!\r\n"));
            }
          }
          else if (location == 1001) // r
          {
            if (myModule.deleteReadSMSmessages() == IRIDIUM_9604_SUCCESS)
            {
              Serial.println(F("\r\nRead messages deleted!\r\n"));
              printReadMessages = true;
            }
            else
            {
              Serial.println(F("\r\nMessages not deleted!\r\n"));
            }
          }
          else if (location == 1002) // s
          {
            if (myModule.deleteReadSentSMSmessages() == IRIDIUM_9604_SUCCESS)
            {
              Serial.println(F("\r\nRead and sent messages deleted!\r\n"));
              printReadMessages = true;
            }
            else
            {
              Serial.println(F("\r\nMessages not deleted!\r\n"));
            }
          }
          else if (location == 1003) // u
          {
            if (myModule.deleteReadSentUnsentSMSmessages() == IRIDIUM_9604_SUCCESS)
            {
              Serial.println(F("\r\nRead, sent and unsent messages deleted!\r\n"));
              printReadMessages = true;
            }
            else
            {
              Serial.println(F("\r\nMessages not deleted!\r\n"));
            }
          }
          else if (location == 1004) // a
          {
            if (myModule.deleteAllSMSmessages() == IRIDIUM_9604_SUCCESS)
            {
              Serial.println(F("\r\nAll messages deleted!\r\n"));
              printReadMessages = true;
            }
            else
            {
              Serial.println(F("\r\nMessages not deleted!\r\n"));
            }
          }
          else
            Serial.println(F("\r\nExit...\r\n"));
          selected = true;
        }
        else if ((c >= '0') && (c <= '9'))
        {
          location *= 10; // Multiply by 10
          location += c - '0'; // Add the digit
        }
        else if (c == 'r')
        {
          location = 1001;
        }
        else if (c == 's')
        {
          location = 1002;
        }
        else if (c == 'u')
        {
          location = 1003;
        }
        else if (c == 'a')
        {
          location = 1004;
        }
      }

      delay(10);
      while (Serial.available()) // Discard any LF which followed the CR - so it does not open the menu again
        Serial.read();

      delayCount = 5000;
    }
  }
}
