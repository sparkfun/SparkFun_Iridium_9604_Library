/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NMEA Callback RMC and GLL
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun u-blox GNSS v4 CallbackExample3_GPRMC_and_GPGLL by Paul Clark.
 *
 * Reading NMEA RMC and GLL using a single Callback
 *
 * In this example, we enable the RMC and GLL URCs and tell the library to call the same callback
 * function when either message arrives. The callback checks theData->msgId to see which message
 * it has been called for.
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

void printNMEAdata(nmeaCallbackDataCommon_t *theData)
{
    Serial.println();

    nmeaMessage *msg = myModule.getNmeaMessagePtr(theData);

    if (strcmp(theData->msgId, "RMC") == 0) // Check if this is RMC
    {
      Serial.print("RMC:: UTC time: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "time")); // Print the UTC time

      Serial.print(" Date: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "date")); // UTC date: DDMMYY

      Serial.print(" Lat: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "lat")); // Print the latitude
      Serial.print(" ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "NS")); // Print the North / South indicator

      // getNmeaMessageField returns everything as String
      // Use atoi(), atof() or strtod() to convert to numeric types as needed
      Serial.print(" Long: ");
      double longitude = atof(myModule.getNmeaMessageFieldCallback(msg, "lon").c_str()); // Convert String to double
      Serial.print(longitude, 8); // Print the longitude with 8 decimal places
      Serial.print(" ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "EW")); // Print the East / West indicator
      Serial.println(" (degrees)");
    }
    else if (strcmp(theData->msgId, "GLL") == 0) // Check if this is GLL
    {
      Serial.print("GLL:: UTC time: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "time")); // Print the UTC time

      Serial.print(" Status: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "status"));

      Serial.print(" Mode: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "posMode"));

      Serial.print(" Lat: ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "lat")); // Print the latitude
      Serial.print(" ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "NS")); // Print the North / South indicator

      // getNmeaMessageField returns everything as String
      // Use atoi(), atof() or strtod() to convert to numeric types as needed
      Serial.print(" Long: ");
      double longitude = atof(myModule.getNmeaMessageFieldCallback(msg, "lon").c_str()); // Convert String to double
      Serial.print(longitude, 8); // Print the longitude with 8 decimal places
      Serial.print(" ");
      Serial.print(myModule.getNmeaMessageFieldCallback(msg, "EW")); // Print the East / West indicator
      Serial.println(" (degrees)");
    }
    else
    {
      Serial.print("printNMEAdata: unsupported message type: ");
      Serial.println(theData->msgId);
    }
}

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

  // Enable the NMEA RMC and GLL messages as URCs: one message per navigation solution (rate 1)
  if (myModule.setNMEAoutput("RMC", 1, IRIDIUM_9604_NMEA_OUTPUT_URC) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput RMC failed!"));
  if (myModule.setNMEAoutput("GLL", 1, IRIDIUM_9604_NMEA_OUTPUT_URC) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput GLL failed!"));

  // Set up callbacks for the NMEA RMC and GLL messages. Call printNMEAdata() each time one arrives.
  // Note: this does not enable the messages (setNMEAoutput does that).
  // All this does is register the callbacks.
  myModule.setNmeaCallbackPtr("RMC", &printNMEAdata);
  myModule.setNmeaCallbackPtr("GLL", &printNMEAdata);
}

void loop()
{
  myModule.bufferedPoll(); // Process the +UUGNMEA URCs. bufferedPoll calls checkCallbacks to call the callback(s)

  Serial.print(".");
  delay(50);
}
