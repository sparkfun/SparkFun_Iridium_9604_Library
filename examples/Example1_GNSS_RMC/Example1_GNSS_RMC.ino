/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * GNSS RMC
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SARA-R5 Example1_GNSS_GPRMC by Paul Clark, November 18th 2020.
 *
 * This example enables the Iridium 9604's built-in GNSS receiver and reads the NMEA RMC message to
 * get position, speed and time data.
 *
 * The SARA-R5 version of this example used gpsEnableRmc / gpsGetRmc (+UGRMC). +UGRMC is deprecated
 * on the Iridium 9604. This version uses the new NMEA support (+UGNMEA): the RMC message is stored
 * in the module's NMEA memory buffer; getNMEA reads (polls) the buffer.
 * See the NMEA_Example sketches for how to receive the NMEA messages as URCs, using callbacks.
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

#define GPS_POLL_RATE 5000 // Read GPS every 5 seconds
unsigned long lastGpsPoll = 0;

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

  // Enable the NMEA RMC message: one message per navigation solution (rate 1); save it in the module's memory buffer
  if (myModule.setNMEAoutput("RMC", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput failed!"));
}

void loop()
{
  if ((lastGpsPoll == 0) || (millis() - lastGpsPoll > GPS_POLL_RATE))
  {
    // getNMEA reads the module's NMEA memory buffer (AT+UGNMEA?) and returns true if an RMC message was found
    if (myModule.getNMEA("RMC"))
    {
      printGPS();
      lastGpsPoll = millis();
    }
    else
    {
      Serial.println(F("No RMC message yet..."));
      delay(1000); // If RMC read fails, wait a second and try again
    }
  }
}

void printGPS(void)
{
  // getNMEAfield returns everything as String
  // Use atoi(), atof() or strtod() to convert to numeric types as needed
  String field;

  Serial.println();
  if (myModule.getNMEAfield("RMC", "time", field))
  {
    Serial.print(F("UTC: "));
    Serial.println(field); // hhmmss.ss
  }
  if (myModule.getNMEAfield("RMC", "date", field))
  {
    Serial.print(F("Date (DDMMYY): "));
    Serial.println(field);
  }
  if (myModule.getNMEAfield("RMC", "lat", field)) // The library converts DDMM.MMMMM to degrees
  {
    double latitude = atof(field.c_str());
    if (myModule.getNMEAfield("RMC", "NS", field) && (field == "S"))
      latitude = 0.0 - latitude;
    Serial.print(F("Latitude: "));
    Serial.println(latitude, 7);
  }
  if (myModule.getNMEAfield("RMC", "lon", field))
  {
    double longitude = atof(field.c_str());
    if (myModule.getNMEAfield("RMC", "EW", field) && (field == "W"))
      longitude = 0.0 - longitude;
    Serial.print(F("Longitude: "));
    Serial.println(longitude, 7);
  }
  if (myModule.getNMEAfield("RMC", "spd", field))
  {
    Serial.print(F("Speed (knots): "));
    Serial.print(field);
  }
  if (myModule.getNMEAfield("RMC", "cog", field))
  {
    Serial.print(F(" @ "));
    Serial.print(field);
    Serial.print(F(" degrees"));
  }
  Serial.println();
  if (myModule.getNMEAfield("RMC", "status", field))
  {
    Serial.print(F("Status: "));
    Serial.println(field); // A = valid; V = invalid
  }
  if (myModule.getNMEAfield("RMC", "posMode", field))
  {
    Serial.print(F("Mode: "));
    Serial.println(field); // N = no fix; E = estimated; A = autonomous; D = differential
  }
  Serial.println();
}
