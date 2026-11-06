/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NMEA Polling GGA and ZDA
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun u-blox GNSS v4 PollingExample5_GPZDA and PeriodicExample2_GPGGA by Paul Clark.
 *
 * Reading NMEA GGA and ZDA by polling
 *
 * The Iridium 9604 can store the NMEA messages in an internal (memory) buffer. AT+UGNMEA? reads
 * all of the stored messages and empties the buffer. getNMEA does this for you, if the message
 * has not been enabled for URC output.
 * This example enables GGA and ZDA, with the memory destination, and polls them once per second.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

// The NMEA message types are inside namespace SparkFun_Iridium_9604
using namespace SparkFun_Iridium_9604;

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

  // Turn the GNSS on. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS)
  // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
  // gpsPower does nothing if the GNSS is already on.
  if (myModule.gpsPower(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("gpsPower failed! Continuing anyway..."));

  // Enable the NMEA GGA and ZDA messages: one message per navigation solution (rate 1); save them in the module's memory buffer
  if (myModule.setNMEAoutput("GGA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput GGA failed!"));
  if (myModule.setNMEAoutput("ZDA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput ZDA failed!"));
}

void loop()
{
  // getNMEA reads the module's NMEA memory buffer (AT+UGNMEA?). Both messages are processed - so the
  // second getNMEA does not need to poll again: it returns true if a fresh ZDA arrived with the GGA
  if (myModule.getNMEA("GGA"))
  {
    nmeaMessage *msg = myModule.getNmeaMessageByName("GGA");
    Serial.print("GGA: UTC time: ");
    Serial.print(myModule.getNmeaMessageField(msg, "time")); // Print the UTC time
    Serial.print(" Lat: ");
    Serial.print(myModule.getNmeaMessageField(msg, "lat"));
    Serial.print(myModule.getNmeaMessageField(msg, "NS"));
    Serial.print(" Lon: ");
    Serial.print(myModule.getNmeaMessageField(msg, "lon"));
    Serial.print(myModule.getNmeaMessageField(msg, "EW"));
    Serial.print(" Fix quality: ");
    Serial.print(myModule.getNmeaMessageField(msg, "quality"));
    Serial.print(" SVs: ");
    Serial.print(myModule.getNmeaMessageField(msg, "numSV"));
    Serial.print(" Alt: ");
    Serial.println(myModule.getNmeaMessageField(msg, "alt"));
  }

  if (myModule.getNMEA("ZDA", false)) // Don't poll again - we just did
  {
    nmeaMessage *msg = myModule.getNmeaMessageByName("ZDA");
    Serial.print("ZDA: UTC time: ");
    Serial.print(myModule.getNmeaMessageField(msg, "time")); // Print the UTC time
    Serial.print(" ");
    Serial.print(myModule.getNmeaMessageField(msg, "day")); // Print the day
    Serial.print("/");
    Serial.print(myModule.getNmeaMessageField(msg, "month")); // Print the month
    Serial.print("/");
    // getNmeaMessageField returns everything as String
    // Use atoi(), atof() or strtod() to convert to numeric types as needed
    int year = atoi(myModule.getNmeaMessageField(msg, "year").c_str()); // Convert String to int
    Serial.println(year);
  }

  delay(1000);
}
