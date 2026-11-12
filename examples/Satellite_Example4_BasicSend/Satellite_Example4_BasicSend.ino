/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Basic Send
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example4_BasicSend example by Mikal Hart and Paul Clark.
 *
 * This example sends a "Hello, world!" message from the satellite modem.
 * If you have activated your account and have credits, this message should arrive at the endpoints
 * (delivery group) you have configured (email address or HTTP POST).
 *
 * The SBD session is non-blocking: setSBDCallback makes sendSBDText return as soon as the session has started.
 * loop() calls bufferedPoll, which calls the callback when the session is complete. Press any key to cancel
 * the session (cancelSBDSession).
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

// Wait for the satellite signal quality, using the +CIEV URCs
// The Iridium 9604 reports the satellite signal quality (0-5 bars) with a +CIEV:0 URC, but only when it changes.
// waitForSatelliteSignalQuality enables the URCs (+CIER) and waits for the first one.
int waitForSignal(void)
{
  Serial.println(F("Waiting for the satellite signal quality..."));
  int signalQuality = myModule.waitForSatelliteSignalQuality(60000); // Wait for up to 60 seconds
  if (signalQuality < 0)
    Serial.println(F("Signal quality not received - the module may not have acquired the ring channel yet."));
  else
  {
    Serial.print(F("On a scale of 0 to 5, signal quality is currently "));
    Serial.print(signalQuality);
    Serial.println(F("."));
  }
  return signalQuality;
}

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

bool sessionStarted = false; // true once the SBD session has started
bool done = false;           // true once the example is complete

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

  myModule.setAllNMEAoutput(0, IRIDIUM_9604_NMEA_OUTPUT_DISABLED); //Disable all NMEA URCs - to avoid debug noise during the message send

  // Example: Print the firmware revision
  Serial.print(F("Firmware Version is "));
  Serial.println(myModule.getFirmwareVersion());

  // Example: Print the satellite IMEI
  Serial.print(F("Satellite IMEI is "));
  Serial.println(myModule.getSatelliteIMEI());

  // Example: Test the signal quality.
  // This returns a number between 0 and 5.
  // 2 or better is preferred.
  waitForSignal();

  // Example: Check the traffic management status. During a traffic management period, SBD sessions fail with error -38
  int loeStatus;
  unsigned long loeTime;
  if ((myModule.getSBDTrafficManagementStatus(&loeStatus, &loeTime) == IRIDIUM_9604_SUCCESS) && (loeStatus == 0) && (loeTime > 0))
  {
    Serial.print(F("A traffic management period is active. It ends in "));
    Serial.print(loeTime);
    Serial.println(F(" seconds"));
  }

  // Make the SBD sessions non-blocking: sendSBDText returns once the session has started.
  // bufferedPoll calls sbdCallback when the session is complete.
  myModule.setSBDCallback(&sbdCallback);

  // Send the message
  Serial.println(F("Trying to send the message.  This might take several minutes."));
  Serial.println(F("Press any key to cancel."));
  IRIDIUM_9604_error_t err = myModule.sendSBDText("Hello, world!");
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("sendSBDText failed: error "));
    Serial.println(err);
    done = true;
  }
  else
    sessionStarted = true;
}

void loop()
{
  // Check for the result of the SBD session (and process any URCs). bufferedPoll calls sbdCallback when the session is complete
  myModule.bufferedPoll();

  if (done)
    return;

  // Is the session still in progress?
  if (myModule.isSBDSessionInProgress())
  {
    // We could do other things here - but no AT commands: the other library methods return IRIDIUM_9604_ERROR_SBD_BUSY

    // Print a dot every second
    static unsigned long lastDot = 0;
    if (millis() - lastDot >= 1000)
    {
      lastDot = millis();
      Serial.print(F("."));
    }

    // Cancel the session if the user presses a key
    if (Serial.available())
    {
      while (Serial.available()) // Empty the serial RX buffer
        Serial.read();
      Serial.println();
      Serial.println(F("Cancelling the SBD session..."));
      myModule.cancelSBDSession(); // The callback is called when the module has ended the session
    }
    return;
  }

  // The session is complete. The callback has been called. getLastSBDSessionStatus returns the status
  if (sessionStarted)
  {
    IRIDIUM_9604_error_t status = myModule.getLastSBDSessionStatus();
    if (status == IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("Hey, it worked!"));

      // Clear the Mobile Originated message buffer
      Serial.println(F("Clearing the MO buffer."));
      IRIDIUM_9604_error_t err = myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear MO buffer
      if (err != IRIDIUM_9604_SUCCESS)
      {
        Serial.print(F("clearSBDBuffers failed: error "));
        Serial.println(err);
      }
    }
    else if (status == IRIDIUM_9604_ERROR_SBD_SESSION_FAILED)
      Serial.println(F("Try again with a better view of the sky."));
  }

  Serial.println(F("Done!"));
  done = true;
}
