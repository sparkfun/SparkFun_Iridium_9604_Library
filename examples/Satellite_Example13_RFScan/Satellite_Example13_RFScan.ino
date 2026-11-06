/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite RF Scan
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * This example performs a scan of the Iridium satellite frequencies (AT+RFSCAN) and prints the RSSI
 * of each of the 252 channels.
 *
 * WARNING: AT+RFSCAN enters a test mode. The module must be rebooted to enter normal operation
 * again. This example resets the module (AT+CFUN=16) when the scan is complete.
 * AT+RFSCAN is documented in the Iridium 9604 "Additional Commands Beta" document.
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

int16_t results[IRIDIUM_9604_RFSCAN_NUM_CHANNELS]; // The RSSI results: 1/10th dBm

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

  Serial.println(F("Scanning... This could take a while."));
  int numResults = 0;
  IRIDIUM_9604_error_t err = myModule.satelliteRFScan(results, &numResults);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("satelliteRFScan failed: error "));
    Serial.println(err);
  }
  else
  {
    Serial.print(F("Number of channels scanned: "));
    Serial.println(numResults);
    for (int i = 0; i < numResults; i++)
    {
      Serial.print(F("Channel "));
      Serial.print(i + 1);
      Serial.print(F(": "));
      Serial.print((float)results[i] / 10.0, 1); // Divide by 10 to get dBm
      Serial.println(F(" dBm"));
    }
  }

  Serial.println(F("Resetting the module to exit the test mode..."));
  if (myModule.reset() != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Reset failed! Please power-cycle the module"));
  else
    Serial.println(F("Done!"));
}

void loop()
{
}
