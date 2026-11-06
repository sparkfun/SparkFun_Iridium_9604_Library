/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Get IMEI
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example1_GetIMEI example by Mikal Hart and Paul Clark.
 *
 * This example requests the Iridium 9604's satellite serial number and satellite (SBD) IMEI, using
 * AT+USATSN. It also reads the satellite system information (AT+USATINFO) and the SBD lock status
 * (AT+CULK?).
 *
 * Note: getIMEI returns the cellular IMEI (AT+GSN). getSatelliteIMEI returns the satellite IMEI.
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

  // Get the satellite serial number and IMEI. +USATSN works in both the cellular and satellite RATs
  String serialNumber, imei;
  if (myModule.getSatelliteSerialNumber(&serialNumber, &imei) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Satellite serial number is "));
    Serial.println(serialNumber);
    Serial.print(F("Satellite IMEI is "));
    Serial.println(imei);
  }
  else
    Serial.println(F("getSatelliteSerialNumber failed!"));

  // Print the cellular IMEI too
  Serial.print(F("Cellular IMEI is "));
  Serial.println(myModule.getIMEI());

  // Print the selected Radio Access Technology
  IRIDIUM_9604_rat_t rat = myModule.getRAT();
  Serial.print(F("The selected RAT is "));
  if (rat == IRIDIUM_9604_RAT_SATELLITE)
    Serial.println(F("Satellite"));
  else if (rat == IRIDIUM_9604_RAT_LTE_CAT_M1)
    Serial.println(F("LTE Cat M1"));
  else
    Serial.println(F("unknown"));

  // +USATINFO is only available in the satellite RAT
  IRIDIUM_9604_sat_info_t info;
  if (myModule.getSatelliteInfo(&info) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Satellite system: "));
    Serial.print(info.op == 1 ? "Iridium" : "unknown");
    Serial.print(F("  Protocol: "));
    Serial.print(info.protocol);
    Serial.print(F("  Network stack version: "));
    Serial.println(info.stackVersion);
  }
  else
    Serial.println(F("getSatelliteInfo failed. (It is only available in the satellite RAT.)"));

  // Check the SBD lock status
  IRIDIUM_9604_lock_status_t lockStatus = myModule.getLockStatus();
  Serial.print(F("SBD lock status: "));
  if (lockStatus == IRIDIUM_9604_LOCK_STATUS_UNLOCKED)
    Serial.println(F("unlocked"));
  else if (lockStatus == IRIDIUM_9604_LOCK_STATUS_LOCKED)
    Serial.println(F("LOCKED! Contact Iridium for the unlock key"));
  else if (lockStatus == IRIDIUM_9604_LOCK_STATUS_PERMANENTLY_LOCKED)
    Serial.println(F("PERMANENTLY LOCKED!"));
  else
    Serial.println(F("unknown"));

  Serial.println(F("Done!"));
}

void loop()
{
}
