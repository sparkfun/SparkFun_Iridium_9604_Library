/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Send Receive
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example6_SendReceive example by Mikal Hart and Paul Clark.
 *
 * This example demonstrates a basic bidirectional transmission.  Before loading this sketch, send a
 * message to your Iridium modem from your control panel or via email.  This sketch will send a
 * binary buffer of 11 bytes, then attempt to read the next incoming messages (if any).
 * It stops when there are no more messages to read.
 *
 * The Iridium 9604 uses HEX encoding for +SBDW and +SBDR. The library does the encoding for you.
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

// Define the binary test message (Fibonacci sequence)
uint8_t buffer[200] =
{ 1, 1, 2, 3, 5, 8, 13, 21, 34, 55, 89 };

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

  // If desired, you can set the SBD session timeout (in seconds) to prevent unhelpful errors.
  // The default is 0 (no timeout). The library's own AT timeout for the session is 5 minutes - see setSBDATTimeout
  //myModule.setSBDSessionTimeout(120);

  // Check the signal quality (optional)
  waitForSignal();
}

static bool messageSent = false;

void loop()
{
  IRIDIUM_9604_error_t err;

  // Read/Write the first time or if there are any remaining messages
  if (!messageSent || myModule.getWaitingMessageCount() > 0)
  {
    size_t bufferSize = sizeof(buffer);

    // First time through send+receive; subsequent loops receive only (send a NULL message)
    if (!messageSent)
      err = myModule.sendReceiveSBDBinary(buffer, 11, buffer, &bufferSize);
    else
      err = myModule.sendReceiveSBDText(NULL, buffer, &bufferSize);

    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("sendReceiveSBD* failed: error "));
      Serial.println(err);
      if (err == IRIDIUM_9604_ERROR_SBD_SESSION_FAILED)
        Serial.println(myModule.getSBDErrorString(myModule.getLastSBDSession().moStatus));
      delay(10000); // Wait before trying again
    }
    else // success!
    {
      messageSent = true;
      Serial.print(F("Inbound buffer size is "));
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
      Serial.print(F("Messages remaining to be retrieved: "));
      Serial.println(myModule.getWaitingMessageCount());
    }

    // If the session failed, keep the MO message: the next attempt writes it again anyway.
    // (On the 9604 firmware 07.01, clearing the MO buffer reboots the module - see enableSBDClearByReset)
    if (err != IRIDIUM_9604_SUCCESS)
      return;

    // Clear the Mobile Originated message buffer to avoid re-sending the message during subsequent loops
    Serial.println(F("Clearing the MO buffer."));
    err = myModule.clearSBDBuffers(IRIDIUM_9604_SBD_CLEAR_MO); // Clear MO buffer
    if (err != IRIDIUM_9604_SUCCESS)
    {
      Serial.print(F("clearSBDBuffers failed: error "));
      Serial.println(err);
    }
  }
}
