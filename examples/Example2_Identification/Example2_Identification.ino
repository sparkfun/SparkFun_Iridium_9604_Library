/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Identification
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: November 18th 2020
 *
 * This example demonstrates how to read the Iridium 9604's:
 *   Manufacturer identification
 *   Model identification
 *   Firmware version identification
 *   Product Serial No.
 *   IMEI identification
 *   IMSI identification
 *   SIM CCID
 *   Subscriber number
 *   Capabilities
 *   SIM state
 *   Satellite serial number and satellite (SBD) IMEI - new for the Iridium 9604
 *   Radio Access Technology - new for the Iridium 9604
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

// Map SIM states to more readable strings
String simStateString[] =
{
  "Not present",      // 0
  "PIN needed",       // 1
  "PIN blocked",      // 2
  "PUK blocked",      // 3
  "Not operational",  // 4
  "Restricted",       // 5
  "Operational"       // 6
};

// processSIMstate is provided to the Iridium 9604 library via a 
// callback setter -- setSIMstateReadCallback. (See setup())
void processSIMstate(IRIDIUM_9604_sim_states_t state)
{
  Serial.println();
  Serial.print(F("SIM state:           "));
  if ((int)state <= 6)
    Serial.print(simStateString[state]);
  else
    Serial.print(String(state));
  Serial.println();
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

  // For the MicroMod Asset Tracker (Iridium 9604), we needed to invert the power pin so it pulls high instead of low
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
    Serial.println(F("Manually power-on (hold the Iridium 9604 On button for 3 seconds) on and try again."));
    while (1) ; // Loop forever on fail
  }
  Serial.println();

  Serial.println("Manufacturer ID:     " + String(myModule.getManufacturerID()));
  Serial.println("Model ID:            " + String(myModule.getModelID()));
  Serial.println("Firmware Version:    " + String(myModule.getFirmwareVersion()));
  Serial.println("Product Serial No.:  " + String(myModule.getSerialNo()));
  Serial.println("IMEI:                " + String(myModule.getIMEI()));
  Serial.println("IMSI:                " + String(myModule.getIMSI()));
  Serial.println("SIM CCID:            " + String(myModule.getCCID()));
  Serial.println("Subscriber No.:      " + String(myModule.getSubscriberNo()));
  Serial.println("Capabilities:        " + String(myModule.getCapabilities()));

  // New for the Iridium 9604: the satellite serial number and the satellite (SBD) IMEI
  Serial.println("Satellite Serial No.:" + String(myModule.getSatelliteSerialNumber()));
  Serial.println("Satellite IMEI:      " + String(myModule.getSatelliteIMEI()));

  // New for the Iridium 9604: the Radio Access Technology - LTE Cat M1 (7) or Satellite (10)
  IRIDIUM_9604_rat_t rat = myModule.getRAT();
  Serial.println("RAT:                 " + String(rat == IRIDIUM_9604_RAT_SATELLITE ? "Satellite" : (rat == IRIDIUM_9604_RAT_LTE_CAT_M1 ? "LTE Cat M1" : "Unknown")));

  // Set a callback to return the SIM state once requested
  myModule.setSIMstateReportCallback(&processSIMstate);
  // Now enable SIM state reporting for states 0 to 6 (by setting the reporting mode LSb)
  if (myModule.setSIMstateReportingMode(1) == IRIDIUM_9604_SUCCESS)
    Serial.println("SIM state reports requested...");
  // You can disable the SIM staus reports again by calling assetTracker.setSIMstateReportingMode(0)
}

void loop()
{
  myModule.poll(); // Keep processing data from the Iridium 9604 so we can extract the SIM status
}
