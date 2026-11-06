/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Automatic Registration
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * This example demonstrates SBD automatic registration (AT+SBDAREG).
 *
 * When automatic registration is enabled, the module monitors its location (Passive Geolocation)
 * and registers with the Gateway when it has moved sufficiently far away from its last registered
 * location. This keeps SBD Ring Alerts working as you move around.
 * The module reports the registration events with +AREG URCs. This example registers a callback for
 * them. New for the Iridium 9604.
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

// Called when a +AREG URC arrives
void autoRegistrationEvent(IRIDIUM_9604_areg_event_t event, int regError)
{
  Serial.println();
  Serial.print(F("Automatic registration event: "));
  switch (event)
  {
  case IRIDIUM_9604_AREG_EVENT_SUGGEST_REGISTRATION:
    Serial.println(F("the module suggests a registration attempt"));
    break;
  case IRIDIUM_9604_AREG_EVENT_SUCCESS:
    Serial.println(F("auto-registration has been performed successfully"));
    break;
  case IRIDIUM_9604_AREG_EVENT_FAILED:
    Serial.println(F("auto-registration has failed and will be retried after a delay"));
    break;
  case IRIDIUM_9604_AREG_EVENT_NO_CHANGE:
    Serial.println(F("the location has not changed enough to require a new registration"));
    break;
  default:
    Serial.println(F("unknown"));
    break;
  }
  Serial.print(F("Registration error: "));
  Serial.print(regError);
  Serial.print(F(" : "));
  Serial.println(myModule.getSBDErrorString(regError));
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

  // Register the callback for the +AREG URCs
  myModule.setSBDAutoRegistrationCallback(&autoRegistrationEvent);

  // Enable automatic registration - and report the "no change" events too
  if (myModule.setSBDAutoRegistration(IRIDIUM_9604_SBDAREG_MODE_AUTOMATIC_REPORT) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setSBDAutoRegistration failed!"));

  IRIDIUM_9604_sbdareg_mode_t mode;
  if (myModule.getSBDAutoRegistration(&mode) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("The automatic registration mode is "));
    Serial.println((int)mode);
  }

  Serial.println(F("Waiting for +AREG events. The module performs Passive Geolocation soon after power-up, then every 20 minutes..."));
}

void loop()
{
  myModule.bufferedPoll(); // Process the +AREG URCs
  delay(10);
}
