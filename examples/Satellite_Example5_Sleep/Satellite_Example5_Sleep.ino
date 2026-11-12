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
 * The SBD session is non-blocking (setSBDCallback): loop() is a state machine which never blocks for long,
 * so your code can do other things while the message is being sent and while the module is powered down.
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

// The SBD session callback. bufferedPoll calls this when the SBD session is complete.
// status: IRIDIUM_9604_SUCCESS, or the reason the session failed / was cancelled.
// session: the +SBDIX result (MO status, MOMSN, MT status, MTMSN, MT length, MT queued) - or nullptr if the
// module did not return a result (ERROR, timeout, or cancelled).
// The callback can call other library methods (the session is complete). Keep it short.
void sbdCallback(IRIDIUM_9604_error_t status, const IRIDIUM_9604_sbd_session_t *session)
{
  Serial.println();
  Serial.print(F("The SBD session is complete. Status: "));
  Serial.print(status);
  if (status == IRIDIUM_9604_SUCCESS)
    Serial.println(F(" (Success)"));
  else if (status == IRIDIUM_9604_ERROR_SBD_SESSION_FAILED)
    Serial.println(F(" (The SBD session failed)"));
  else if (status == IRIDIUM_9604_ERROR_SBD_CANCELLED)
    Serial.println(F(" (Cancelled)"));
  else if (status == IRIDIUM_9604_ERROR_TIMEOUT)
    Serial.println(F(" (Timeout)"));
  else if (status == IRIDIUM_9604_ERROR_ERROR)
  {
    Serial.print(F(" (The module returned an error: "));
    Serial.print(myModule.getLastErrorText());
    Serial.println(F(")"));
  }
  else
    Serial.println();

  if (session != nullptr)
  {
    Serial.print(F("MO status: "));
    Serial.print(session->moStatus);
    Serial.print(F(" ("));
    Serial.print(myModule.getSBDErrorString(session->moStatus));
    Serial.print(F(")  MOMSN: "));
    Serial.print(session->moMSN);
    Serial.print(F("  MT status: "));
    Serial.print(session->mtStatus);
    Serial.print(F("  MT messages waiting: "));
    Serial.println(session->mtQueued);
  }
}

// loop() is a state machine
typedef enum
{
  POWER_ON,     // Power the module on, begin, send the message
  WAIT_FOR_SBD, // Wait for the SBD session to complete
  POWER_OFF,    // Power the module down
  SLEEP         // Wait for the next transmit time
} state_t;
state_t state = POWER_ON;
unsigned long sleepStart = 0;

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

  // Make the SBD sessions non-blocking: sendSBDText returns once the session has started.
  // bufferedPoll calls sbdCallback when the session is complete.
  myModule.setSBDCallback(&sbdCallback);
}

void loop()
{
  switch (state)
  {
  case POWER_ON:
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
      break;
    }
    Serial.println(F("Iridium 9604 connected!"));

    // Select the satellite RAT - if needed. The selection is stored in non-volatile memory, so this
    // only reboots the module the first time
    if (myModule.setRAT(IRIDIUM_9604_RAT_SATELLITE) != IRIDIUM_9604_SUCCESS)
      Serial.println(F("setRAT failed!"));

    // Start sending the message. sendSBDText returns once the session has started
    Serial.println(F("Trying to send the message.  This might take several minutes."));
    char message[32];
    snprintf(message, sizeof(message), "Hello from millis %lu", millis());
    IRIDIUM_9604_error_t err = myModule.sendSBDText(message);
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("sendSBDText failed: error "));
      Serial.println(err);
      state = POWER_OFF;
    }
    else
      state = WAIT_FOR_SBD;
  }
  break;

  case WAIT_FOR_SBD:
    // Check for the result of the SBD session. bufferedPoll calls sbdCallback when the session is complete
    myModule.bufferedPoll();
    if (!myModule.isSBDSessionInProgress())
    {
      if (myModule.getLastSBDSessionStatus() == IRIDIUM_9604_SUCCESS)
        Serial.println(F("Hey, it worked!"));
      state = POWER_OFF;
    }
    // Your code can do other things here - while the message is being sent
    break;

  case POWER_OFF:
  {
    // Power the module down
    Serial.println(F("Powering the module down (AT+CPWROFF)..."));
    IRIDIUM_9604_error_t err = myModule.modulePowerOff();
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("modulePowerOff failed: error "));
      Serial.println(err);
    }
    Serial.println(F("Sleeping for 5 minutes..."));
    sleepStart = millis();
    state = SLEEP;
  }
  break;

  case SLEEP:
    // Your code can do other things here - while the module is powered down
    if (millis() - sleepStart >= TRANSMIT_INTERVAL)
    {
      Serial.println(F("Wake up!"));
      state = POWER_ON;
    }
    break;
  }
}
