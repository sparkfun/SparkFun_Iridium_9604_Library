/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Ring
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example7_Ring example by Mikal Hart and Paul Clark.
 *
 * This example demonstrates how to use SBD Ring Alerts to detect when inbound messages are available
 * and retrieve them.
 *
 * The Iridium 9602 / 9603 example used the RING line. This example checks the SBD ring alert flag
 * instead, using AT+SBDSX. (The RA flag is set whenever the module receives an SBD ring alert.)
 * When the flag is set, the sketch answers the ring alert with AT+SBDIXA.
 *
 * For ring alerts to be delivered, the module must be registered with the Gateway: AT+SBDIX always
 * attempts a registration, so the sketch starts with a mailbox check.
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

  // On the 9604 firmware 07.01, AT+SBDD (clear the SBD buffers) fails. Allow clearSBDBuffers to reboot the module instead
  myModule.enableSBDClearByReset();

  // Check signal quality for fun.
  waitForSignal();

  // Check network available for fun.
  Serial.print(F("Network is "));
  if (myModule.isSatelliteServiceAvailable() != 1) Serial.print(F("NOT "));
  Serial.println(F("available!"));

  // Register for ring alerts: do a mailbox check. SBDIX always attempts an SBD registration
  Serial.println(F("Registering for ring alerts (mailbox check). This might take several minutes."));
  uint8_t buffer[200];
  size_t bufferSize = sizeof(buffer);
  IRIDIUM_9604_error_t err = myModule.sendReceiveSBDText(NULL, buffer, &bufferSize);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Mailbox check failed: error "));
    Serial.println(err);
  }

  Serial.println(F("Begin waiting for RING..."));
}

void loop()
{
  static IRIDIUM_9604_error_t err = IRIDIUM_9604_SUCCESS;

  delay(5000UL); // Go round the loop no more than once every 5 seconds

  myModule.bufferedPoll(); // Process any URCs

  bool ring = myModule.hasRingAlert(); // Check the ring alert flag (AT+SBDSX)
  if (ring || myModule.getWaitingMessageCount() > 0 || err != IRIDIUM_9604_SUCCESS)
  {
    if (ring)
      Serial.println(F("RING alert! Let's try to read the incoming message."));
    else if (myModule.getWaitingMessageCount() > 0)
      Serial.println(F("Waiting messages available.  Let's try to read them."));
    else
      Serial.println(F("Let's try again."));

    // Clear the Mobile Originated message buffer - just in case it has an old message in it!
    Serial.println(F("Clearing the MO buffer (just in case)."));
    err = myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear MO buffer
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("clearSBDBuffers failed: error "));
      Serial.println(err);
      return;
    }

    // Answer the ring alert with AT+SBDIXA (or check the mailbox with AT+SBDIX)
    IRIDIUM_9604_sbd_session_t session;
    err = myModule.sbdSessionExtended(&session, ring);
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("sbdSessionExtended failed: error "));
      Serial.println(err);
      return;
    }
    int moStatus = abs(session.moStatus);
    if (moStatus > 4)
    {
      Serial.print(F("The SBD session failed: "));
      Serial.println(myModule.getSBDErrorString(session.moStatus));
      err = IRIDIUM_9604_ERROR_SBD_SESSION_FAILED;
      return;
    }

    if (session.mtStatus == 1) // Message received
    {
      uint8_t buffer[IRIDIUM_9604_SBD_MAX_MT_LENGTH];
      size_t bufferSize = 0;
      err = myModule.readSBDData(buffer, sizeof(buffer), &bufferSize);
      if (err != IRIDIUM_9604_SUCCESS)
      {
        Serial.print(F("readSBDData failed: error "));
        Serial.println(err);
        return;
      }

      Serial.println(F("Message received!"));
      Serial.print(F("Inbound message size is "));
      Serial.println(bufferSize);
      for (int i=0; i<(int)bufferSize; ++i)
      {
        Serial.print(buffer[i], HEX);
        if (isprint(buffer[i]))
        {
          Serial.print(F("("));
          Serial.write(buffer[i]);
          Serial.print(F(")"));
        }
        Serial.print(F(" "));
      }
      Serial.println();
    }
    else if (session.mtStatus == 0)
      Serial.println(F("No message waiting."));
    else
      Serial.println(F("An error occurred while attempting to receive the message."));

    Serial.print(F("Messages remaining to be retrieved: "));
    Serial.println(myModule.getWaitingMessageCount());
    Serial.println();
  }
}
