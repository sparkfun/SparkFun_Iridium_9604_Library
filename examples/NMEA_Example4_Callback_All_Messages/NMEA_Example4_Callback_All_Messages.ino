/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * NMEA Callback All Messages
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Reading all thirteen NMEA messages supported by AT+UGNMEA using callbacks:
 * DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST, GSV, RMC, VLW, VTG and ZDA
 *
 * This example enables all thirteen messages as URCs, using setAllNMEAoutput, and registers the
 * same callback for each one.
 *
 * Note: that is a lot of URCs! Use a baud rate of 115200 or more.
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

// One callback for all thirteen messages. For each message, print the message ID and the first few fields.
// The full list of field names for each message is in the library src/nmeaMessages folder.
void printNMEAdata(nmeaCallbackDataCommon_t *theData)
{
  nmeaMessage *msg = myModule.getNmeaMessagePtr(theData);

  Serial.println();
  Serial.print(theData->msgId);
  Serial.print(F(": "));

  // Every message has a first field named xx + msgId: the Talker ID + message ID. E.g. "GNGGA"
  String xxField = String("xx") + String(theData->msgId);
  Serial.print(myModule.getNmeaMessageFieldCallback(msg, xxField.c_str()));

  if ((strcmp(theData->msgId, "GGA") == 0) || (strcmp(theData->msgId, "GNS") == 0))
  {
    Serial.print(F(" time: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "time"));
    Serial.print(F(" lat: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "lat"));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "NS"));
    Serial.print(F(" lon: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "lon"));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "EW"));
    Serial.print(F(" numSV: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "numSV"));
    Serial.print(F(" alt: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "alt"));
  }
  else if ((strcmp(theData->msgId, "RMC") == 0) || (strcmp(theData->msgId, "GLL") == 0))
  {
    Serial.print(F(" time: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "time"));
    Serial.print(F(" status: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "status"));
    Serial.print(F(" posMode: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "posMode"));
  }
  else if (strcmp(theData->msgId, "GSA") == 0)
  {
    Serial.print(F(" navMode: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "navMode"));
    Serial.print(F(" PDOP: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "PDOP"));
    Serial.print(F(" svids:"));
    for (int i = 1; i <= 12; i++) // GSA always has 12 svid fields: svid1 to svid12. Unused fields are empty
    {
      String svidField = String("svid") + String(i);
      String svid = myModule.getNmeaMessageFieldCallback(msg, svidField.c_str());
      if (svid.length() > 0)
      {
        Serial.print(F(" "));
        Serial.print(svid);
      }
    }
  }
  else if (strcmp(theData->msgId, "GSV") == 0)
  {
    Serial.print(F(" msgNum: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "msgNum"));
    Serial.print(F(" of "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "numMsg"));
    Serial.print(F(" numSV: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "numSV"));
  }
  else if (strcmp(theData->msgId, "GRS") == 0)
  {
    Serial.print(F(" residual1: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "residual1"));
  }
  else if (strcmp(theData->msgId, "GST") == 0)
  {
    Serial.print(F(" rangeRms: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "rangeRms"));
    Serial.print(F(" stdLat: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "stdLat"));
  }
  else if (strcmp(theData->msgId, "GBS") == 0)
  {
    Serial.print(F(" errLat: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "errLat"));
    Serial.print(F(" errLon: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "errLon"));
  }
  else if (strcmp(theData->msgId, "VTG") == 0)
  {
    Serial.print(F(" cogt: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "cogt"));
    Serial.print(F(" sogk: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "sogk"));
  }
  else if (strcmp(theData->msgId, "VLW") == 0)
  {
    Serial.print(F(" tgd: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "tgd"));
    Serial.print(F(" gd: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "gd"));
  }
  else if (strcmp(theData->msgId, "ZDA") == 0)
  {
    Serial.print(F(" time: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "time"));
    Serial.print(F(" date: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "day"));
    Serial.print(F("/"));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "month"));
    Serial.print(F("/"));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "year"));
  }
  else if (strcmp(theData->msgId, "DTM") == 0)
  {
    Serial.print(F(" datum: "));
    Serial.print(myModule.getNmeaMessageFieldCallback(msg, "datum"));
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

  // Enable all thirteen NMEA messages as URCs: one message per navigation solution (rate 1)
  if (myModule.setAllNMEAoutput(1, IRIDIUM_9604_NMEA_OUTPUT_URC) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setAllNMEAoutput failed! (Some messages may not be enabled)"));

  // Set up a callback for each message. Call printNMEAdata() each time one arrives.
  for (int i = 0; i < IRIDIUM_9604_NUM_NMEA_MESSAGES; i++)
  {
    if (!myModule.setNmeaCallbackPtr(IRIDIUM_9604_NMEA_MESSAGES[i], &printNMEAdata))
    {
      Serial.print(F("setNmeaCallbackPtr failed for "));
      Serial.println(IRIDIUM_9604_NMEA_MESSAGES[i]);
    }
  }
}

void loop()
{
  myModule.bufferedPoll(); // Process the +UUGNMEA URCs. bufferedPoll calls checkCallbacks to call the callback(s)
}
