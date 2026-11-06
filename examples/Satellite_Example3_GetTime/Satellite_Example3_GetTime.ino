/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Get Time
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example3_GetTime example by Mikal Hart and Paul Clark.
 *
 * This example gets the time.
 *
 * The Iridium 9602 / 9603 example read the Iridium system time with AT-MSSTM. AT-MSSTM is not part
 * of the Iridium 9604 AT command set. The Iridium 9604 has a built-in GNSS, so this example gets
 * the UTC time and date from the GNSS NMEA ZDA message instead. It also sets the module's real
 * time clock from the GNSS (AT+UGTMR) and prints it (AT+CCLK?).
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

  // Turn the GNSS on. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS)
  // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
  // gpsPower does nothing if the GNSS is already on.
  if (myModule.gpsPower(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("gpsPower failed! Continuing anyway..."));

  // Enable the NMEA ZDA (time and date) message: one message per navigation solution; save it in the module's memory buffer
  if (myModule.setNMEAoutput("ZDA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput failed!"));
}

void loop()
{
  static bool clockSet = false; // Set the module clock from the GNSS once the GNSS time is valid

  if (myModule.getNMEA("ZDA")) // Poll the ZDA message
  {
    nmeaMessage *msg = myModule.getNmeaMessageByName("ZDA");
    String time = myModule.getNmeaMessageField(msg, "time"); // hhmmss.ss
    if (time.length() >= 6)
    {
      char buf[80];
      snprintf(buf, sizeof(buf), "GNSS time: %s-%s-%s %c%c:%c%c:%c%c UTC",
              myModule.getNmeaMessageField(msg, "year").c_str(),
              myModule.getNmeaMessageField(msg, "month").c_str(),
              myModule.getNmeaMessageField(msg, "day").c_str(),
              time[0], time[1], time[2], time[3], time[4], time[5]);
      Serial.println(buf);

      if (!clockSet)
      {
        // In the satellite RAT, nothing else sets the module clock. Set it from the GNSS UTC time (AT+UGTMR)
        if (myModule.setClockFromGNSS() == IRIDIUM_9604_SUCCESS)
        {
          Serial.println(F("Module clock set from the GNSS"));
          clockSet = true;
        }
        else
          Serial.println(F("setClockFromGNSS failed!"));
      }
    }
    else
      Serial.println(F("The GNSS time is not yet valid"));
  }
  else
    Serial.println(F("No ZDA message yet"));

  Serial.print(F("Module clock: "));
  Serial.println(myModule.clock()); // "yy/MM/dd,hh:mm:ss+TZ"

  delay(10 * 1000UL);
}
