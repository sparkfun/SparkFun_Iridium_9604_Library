/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NMEA Callback GSV
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun u-blox GNSS v4 CallbackExample7_NMEA_GSV by Paul Clark.
 *
 * Reading NMEA GSV using a Callback
 *
 * When NMEA GSV messages are enabled, the GNSS outputs multiple messages as defined by the
 * NMEA 0183 specification:
 * GPGSV indicates the message contains information for GPS SVs. "GP" is the Talker ID.
 * GLGSV indicates the message contains information for GLONASS SVs. "GL" is the Talker ID.
 * Messages are output in groups, of up to 9 messages per constellation.
 * The Iridium 9604 delivers each GSV message as a separate +UUGNMEA URC. The library buffers them
 * (in a ring buffer) and calls the callback once for each message.
 * This example demonstrates how to read multiple GSV messages using a callback, and how to read
 * the repeated (per-satellite) fields by block index.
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

volatile bool printHeader = true;

void printGSVdata(nmeaCallbackDataCommon_t *theData)
{
  if (printHeader)
  {
    Serial.println();
    Serial.println("Signal             svid elv  az cno");
    printHeader = false;
  }

  nmeaMessage *msg = myModule.getNmeaMessagePtr(theData);

  String xxGSV = myModule.getNmeaMessageFieldCallback(msg, "xxGSV"); // Get the Talker ID + GSV
  String signalId = myModule.getNmeaMessageFieldCallback(msg, "signalId"); // Get the signal ID
  String signal;

  // The Iridium 9604's built-in GNSS is a u-blox M10. It receives a single frequency band (L1 / E1 / B1)
  if (xxGSV == "GPGSV") // GPS / SBAS
  {
    if (signalId == "1") signal = String("GPS/SBAS L1 C/A    ");
    else signal = String("GPS UNKNOWN        ");
  }
  else if (xxGSV == "GAGSV")
  {
    if (signalId == "7") signal = String("Galileo E1 C/B     ");
    else signal = String("Galileo UNKNOWN    ");
  }
  else if (xxGSV == "GBGSV")
  {
    if (signalId == "1") signal = String("BeiDou B1I D1/D2   ");
    else if (signalId == "3") signal = String("BeiDou B1 Cp/Cd    ");
    else signal = String("BeiDou UNKNOWN     ");
  }
  else if (xxGSV == "GQGSV")
  {
    if (signalId == "1") signal = String("QZSS L1 C/A        ");
    else if (signalId == "4") signal = String("QZSS L1 S          ");
    else signal = String("QZSS UNKNOWN       ");
  }
  else if (xxGSV == "GLGSV")
  {
    if (signalId == "1") signal = String("GLONASS L1 OF      ");
    else signal = String("GLONASS UNKNOWN    ");
  }
  else signal = String("UNKNOWN            ");

  for (uint8_t block = 0; block < 4; block++) // GSV can hold up to 4 blocks
  {
    if (myModule.getNmeaMessageBlockFieldCallback(msg, block, "svid").length() > 0)
    {
      Serial.print(signal);

      // Adjust the SV number if needed
      String svid_str = myModule.getNmeaMessageBlockFieldCallback(msg, block, "svid");
      int svid = atoi(myModule.getNmeaMessageBlockFieldCallback(msg, block, "svid").c_str());
      if (xxGSV == "GPGSV") // SBAS SVs S120-S151 are numbered 33-64
        if ((svid >= 33) && (svid <= 64))
          svid_str = String(svid + 87);
      if (xxGSV == "GLGSV") // GLONASS SVs R1-R32 are numbered 65-96
        svid_str = String(svid - 64);
      printPadded(svid_str, 4);

      printPadded(myModule.getNmeaMessageBlockFieldCallback(msg, block, "elv"), 4);
      printPadded(myModule.getNmeaMessageBlockFieldCallback(msg, block, "az"), 4);
      printPadded(myModule.getNmeaMessageBlockFieldCallback(msg, block, "cno"), 4);
      Serial.println();
    }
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

  // Enable the NMEA GSV message as a URC, every two navigation solutions
  if (myModule.setNMEAoutput("GSV", 2, IRIDIUM_9604_NMEA_OUTPUT_URC) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput failed!"));

  // Set up a callback for NMEA GSV messages. Call printGSVdata() each time one arrives.
  // Note: this does not enable the GSV message (setNMEAoutput does that).
  // All this does is register the callback.
  myModule.setNmeaCallbackPtr("GSV", &printGSVdata);
}

void loop()
{
  myModule.bufferedPoll(); // Process the +UUGNMEA URCs. bufferedPoll calls checkCallbacks to call the callback(s)

  Serial.print(".");
  delay(50);
  printHeader = true;
}

// Print a String, right-justified with space padding as needed
void printPadded(String str, uint8_t padding)
{
  for (uint8_t p = str.length(); p < padding; p++)
    Serial.print(" ");
  Serial.print(str);
}
