/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Sleep
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example5_Sleep example by Mikal Hart and Paul Clark.
 *
 * This example shows how to power the Iridium 9604 down between transmissions to save power.
 * The strategy is to call begin() to start, then modulePowerOff() (AT+CPWROFF) when you are done.
 * modulePowerOn() pulses the PWR_ON pin to turn the module back on - so the library needs to know
 * which GPIO pin is connected to PWR_ON.
 * This sketch sends a message every 5 minutes, powering the module down in between.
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
//SFE_IRIDIUM_9604 myModule; // This example needs the PWR_ON pin. See below

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// We need to tell the library what GPIO pin is connected to the module's PWR_ON pin.
// Change the pin number if required.
#define PWR_ON_PIN 34 // Change this to match your hardware
SFE_IRIDIUM_9604 myModule(PWR_ON_PIN);

#define TRANSMIT_INTERVAL (5UL * 60UL * 1000UL) // Send a message every 5 minutes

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
}

void loop()
{
  // Power the module on
  Serial.println(F("Powering the module on..."));
  myModule.modulePowerOn();
  delay(5000); // Give the module time to start

  // Initialize the Iridium 9604
  if (!myModule.begin(moduleSerial, 115200))
  {
    Serial.println(F("Unable to communicate with the Iridium 9604. Trying again in 10 seconds..."));
    delay(10000);
    return;
  }
  Serial.println(F("Iridium 9604 connected!"));

  // Select the satellite RAT - if needed. The selection is stored in non-volatile memory, so this
  // only reboots the module the first time
  if (myModule.setRAT(IRIDIUM_9604_RAT_SATELLITE) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setRAT failed!"));

  // Send the message
  Serial.println(F("Trying to send the message.  This might take several minutes."));
  char message[32];
  snprintf(message, sizeof(message), "Hello from millis %lu", millis());
  IRIDIUM_9604_error_t err = myModule.sendSBDText(message);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("sendSBDText failed: error "));
    Serial.println(err);
  }
  else
  {
    Serial.println(F("Hey, it worked!"));
  }

  // Power the module down
  Serial.println(F("Powering the module down (AT+CPWROFF)..."));
  err = myModule.modulePowerOff();
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("modulePowerOff failed: error "));
    Serial.println(err);
  }

  // Sleep
  Serial.println(F("Sleeping for 5 minutes..."));
  delay(TRANSMIT_INTERVAL);

  // Wake
  Serial.println(F("Wake up!"));
}
