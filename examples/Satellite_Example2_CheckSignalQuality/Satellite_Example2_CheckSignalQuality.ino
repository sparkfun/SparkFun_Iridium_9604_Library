/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Check Signal Quality
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example2_CheckCSQ example by Mikal Hart and Paul Clark.
 *
 * This example checks the satellite signal quality and service availability.
 *
 * The Iridium 9602 / 9603 reported the signal quality with AT+CSQ. On the Iridium 9604, AT+CSQ is
 * for the cellular RAT only. The satellite signal quality (0-5 bars) and service availability are
 * reported by the +CIEV URCs - enabled with AT+CIER. This example registers callbacks for both.
 * It also checks the SBD registration status (AT+SBDREG?) every 10 seconds.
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

// Called whenever the signal quality changes
void signalQualityChanged(int signalQuality)
{
  Serial.println();
  Serial.print(F("On a scale of 0 to 5, signal quality is currently "));
  Serial.print(signalQuality);
  Serial.println(F("."));
}

// Called whenever the service availability changes
void serviceAvailabilityChanged(bool serviceAvailable)
{
  Serial.println();
  Serial.print(F("The Iridium network service is "));
  if (!serviceAvailable)
    Serial.print(F("NOT "));
  Serial.println(F("available."));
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

  // Register the callbacks for the +CIEV URCs
  myModule.setSatelliteSignalQualityCallback(&signalQualityChanged);
  myModule.setSatelliteServiceAvailabilityCallback(&serviceAvailabilityChanged);

  // Enable indicator event reporting: signal quality and service availability
  if (myModule.setIndicatorEventReporting(IRIDIUM_9604_CIER_MODE_ENABLE, true, true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setIndicatorEventReporting failed!"));

  Serial.println(F("Waiting for +CIEV indicator events. The signal quality is only reported when it changes..."));
}

void loop()
{
  myModule.bufferedPoll(); // Process the +CIEV URCs

  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000) // Every 10 seconds
  {
    lastCheck = millis();
    IRIDIUM_9604_sbdreg_status_t reg = myModule.getSBDRegistrationStatus();
    Serial.println();
    Serial.print(F("SBD registration status: "));
    if (reg == IRIDIUM_9604_SBDREG_DETACHED) Serial.println(F("detached"));
    else if (reg == IRIDIUM_9604_SBDREG_NOT_REGISTERED) Serial.println(F("not registered"));
    else if (reg == IRIDIUM_9604_SBDREG_REGISTERED) Serial.println(F("registered"));
    else if (reg == IRIDIUM_9604_SBDREG_DENIED) Serial.println(F("denied"));
    else Serial.println(F("unknown"));
    Serial.print(F("Latest signal quality: "));
    Serial.print(myModule.getSatelliteSignalQuality()); // -1 if not yet known
    Serial.print(F("  Service available: "));
    Serial.println(myModule.isSatelliteServiceAvailable()); // -1 if not yet known
  }
}
