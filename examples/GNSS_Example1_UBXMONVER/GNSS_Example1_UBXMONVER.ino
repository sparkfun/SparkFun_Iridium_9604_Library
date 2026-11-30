/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * GNSS: poll UBX-MON-VER
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * The Iridium 9604 contains a u-blox GNSS receiver. AT+UGUBX sends a UBX message - embedded in the AT command,
 * as hex - to the GNSS, and returns its response. This example polls UBX-MON-VER and prints the GNSS software and
 * hardware versions and the extension strings: these include the firmware version (e.g. "FWVER=SPG 5.10"), the
 * protocol version and the supported GNSS systems.
 *
 * sendUBXmessage() builds the UBX message (sync chars, class, ID, length, payload, checksum), sends it with
 * AT+UGUBX, and converts the hex response back into bytes. sendUBX() sends a message which is already in hex.
 *
 * The GNSS must be on. This example works in either RAT (LTE Cat M1 or satellite): it does not change the RAT.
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

const uint8_t UBX_CLASS_MON = 0x0A;
const uint8_t UBX_MON_VER = 0x04;

// The UBX-MON-VER payload: swVersion (30 characters), hwVersion (10 characters), then zero or more 30-character
// extension strings. Each is NULL-terminated if shorter than its field
const size_t MON_VER_SW_LEN = 30;
const size_t MON_VER_HW_LEN = 10;
const size_t MON_VER_EXT_LEN = 30;

uint8_t response[512]; // The complete response message: header (6), payload, checksum (2)

// Print a fixed-length string field. Stops at the first NULL
void printField(const uint8_t *field, size_t len)
{
  for (size_t i = 0; (i < len) && (field[i] != 0); i++)
    Serial.write(field[i]);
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

  // Turn the GNSS on. On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
  // gpsPower does nothing if the GNSS is already on.
  if (myModule.gpsPower(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("gpsPower failed! Continuing anyway..."));

  // Poll UBX-MON-VER: class 0x0A, ID 0x04, no payload. (The hex is "B5620A0400000E34")
  Serial.println(F("Polling UBX-MON-VER..."));
  size_t responseLen = 0;
  IRIDIUM_9604_error_t err = myModule.sendUBXmessage(UBX_CLASS_MON, UBX_MON_VER, nullptr, 0,
                                                     response, sizeof(response), &responseLen);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("sendUBXmessage failed! Error: "));
    Serial.println((int)err);
    while (1)
      ; // Do nothing more
  }

  // Check the response: sync chars, class, ID and length
  if ((responseLen < 8) || (response[0] != 0xB5) || (response[1] != 0x62) ||
      (response[2] != UBX_CLASS_MON) || (response[3] != UBX_MON_VER))
  {
    Serial.print(F("Unexpected response! Length: "));
    Serial.println(responseLen);
    while (1)
      ; // Do nothing more
  }
  size_t payloadLen = (size_t)response[4] | ((size_t)response[5] << 8);
  if ((payloadLen < (MON_VER_SW_LEN + MON_VER_HW_LEN)) || (responseLen < (payloadLen + 6)))
  {
    Serial.print(F("The response is too short! Payload length: "));
    Serial.print(payloadLen);
    Serial.print(F(" Bytes received: "));
    Serial.println(responseLen);
    while (1)
      ; // Do nothing more
  }

  // Check the checksum (if it was received)
  if (responseLen >= (payloadLen + 8))
  {
    uint8_t ckA = 0, ckB = 0;
    for (size_t i = 2; i < (payloadLen + 6); i++)
    {
      ckA += response[i];
      ckB += ckA;
    }
    if ((ckA != response[payloadLen + 6]) || (ckB != response[payloadLen + 7]))
      Serial.println(F("Warning: checksum error!"));
  }

  const uint8_t *payload = &response[6];

  Serial.println();
  Serial.print(F("Software version: "));
  printField(&payload[0], MON_VER_SW_LEN);
  Serial.println();

  Serial.print(F("Hardware version: "));
  printField(&payload[MON_VER_SW_LEN], MON_VER_HW_LEN);
  char hwVersion[MON_VER_HW_LEN + 1] = {0};
  memcpy(hwVersion, &payload[MON_VER_SW_LEN], MON_VER_HW_LEN);
  if (strcmp(hwVersion, "000A0000") == 0)
    Serial.print(F(" (u-blox M10)"));
  else if (strcmp(hwVersion, "00190000") == 0)
    Serial.print(F(" (u-blox M9 / F9)"));
  else if (strcmp(hwVersion, "00080000") == 0)
    Serial.print(F(" (u-blox 8 / M8)"));
  Serial.println();

  // The extension strings
  size_t numExtensions = (payloadLen - MON_VER_SW_LEN - MON_VER_HW_LEN) / MON_VER_EXT_LEN;
  for (size_t i = 0; i < numExtensions; i++)
  {
    Serial.print(F("Extension "));
    Serial.print(i + 1);
    Serial.print(F(": "));
    printField(&payload[MON_VER_SW_LEN + MON_VER_HW_LEN + (i * MON_VER_EXT_LEN)], MON_VER_EXT_LEN);
    Serial.println();
  }

  Serial.println();
  Serial.println(F("Done"));
}

void loop()
{
  // Nothing to do here
}
