/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Satellite Beacon
 * By: Claude, directed by Paul Clark @ SparkFun Electronics
 *
 * Based on the SparkFun IridiumSBD I2C Arduino Library Example8_Beacon example by Mikal Hart and Paul Clark.
 *
 * This example shows how you might use the Iridium 9604's built-in GNSS with the satellite modem to
 * create a beacon device that periodically transmits a location message to the configured endpoints.
 *
 * The Iridium 9602 / 9603 example needed a separate u-blox GNSS receiver. The Iridium 9604 has one
 * built in. This example reads the position from the NMEA GGA message.
 *
 * The SBD session is non-blocking (setSBDCallback): loop() is a state machine which never blocks for long,
 * so your code can do other things while the GNSS is getting a fix and while the message is being sent.
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

// The NMEA message types are inside namespace SparkFun_Iridium_9604
using namespace SparkFun_Iridium_9604;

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

// Time between transmissions (seconds)
#define BEACON_INTERVAL 600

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
  WAIT_FOR_FIX, // Poll the GGA message until the GNSS has a fix (for up to 5 minutes)
  WAIT_FOR_SBD, // Wait for the SBD session to complete
  WAIT          // Wait for the next transmit time
} state_t;
state_t state = WAIT_FOR_FIX;
unsigned long loopStartTime = 0; // When the current beacon cycle started
unsigned long lastPoll = 0;      // When the GGA message was last polled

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

  // Turn the GNSS on. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS)
  // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
  // gpsPower does nothing if the GNSS is already on.
  if (myModule.gpsPower(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("gpsPower failed! Continuing anyway..."));

  // Enable the NMEA GGA message: one message per navigation solution; save it in the module's memory buffer
  if (myModule.setNMEAoutput("GGA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("setNMEAoutput failed!"));

  // Make the SBD sessions non-blocking: sendSBDText returns once the session has started.
  // bufferedPoll calls sbdCallback when the session is complete.
  myModule.setSBDCallback(&sbdCallback);

  Serial.println(F("Beginning to listen for GPS traffic..."));
  loopStartTime = millis();
}

// Read the position from the GGA message, and start sending it. Returns true if the SBD session has started
bool sendPosition(void)
{
  String field;
  double latitude = 0.0, longitude = 0.0, altitude = 0.0;
  if (myModule.getNMEAfield("GGA", "lat", field)) // The library converts DDMM.MMMMM to degrees
    latitude = atof(field.c_str());
  if (myModule.getNMEAfield("GGA", "NS", field) && (field == "S"))
    latitude = 0.0 - latitude;
  if (myModule.getNMEAfield("GGA", "lon", field))
    longitude = atof(field.c_str());
  if (myModule.getNMEAfield("GGA", "EW", field) && (field == "W"))
    longitude = 0.0 - longitude;
  if (myModule.getNMEAfield("GGA", "alt", field))
    altitude = atof(field.c_str());

  Serial.print(F("Lat: "));
  Serial.print(latitude, 6);
  Serial.print(F(" Lon: "));
  Serial.print(longitude, 6);
  Serial.print(F(" (degrees)"));
  Serial.print(F(" Alt: "));
  Serial.print(altitude, 2);
  Serial.println(F(" (m)"));

  // Construct the message in the format: lat,lon,alt
  char outBuffer[60]; // Always try to keep message short
  String latStr = String(latitude, 6);
  String lonStr = String(longitude, 6);
  String altStr = String(altitude, 2);
  snprintf(outBuffer, sizeof(outBuffer), "%s,%s,%s", latStr.c_str(), lonStr.c_str(), altStr.c_str());

  Serial.print(F("Transmitting message '"));
  Serial.print(outBuffer);
  Serial.println(F("'"));

  // Start sending the message. sendSBDText returns once the session has started
  IRIDIUM_9604_error_t err = myModule.sendSBDText(outBuffer);
  if (err != IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Transmission failed with error code "));
    Serial.println(err);
    return false;
  }
  return true;
}

void loop()
{
  switch (state)
  {
  case WAIT_FOR_FIX:
    // Poll the GGA message once per second, for up to 5 minutes
    if (millis() - lastPoll >= 1000)
    {
      lastPoll = millis();
      String quality;
      // GGA quality: 0 = no fix; 1 = autonomous GNSS fix; 2 = differential; 6 = estimated
      if (myModule.getNMEA("GGA") && myModule.getNMEAfield("GGA", "quality", quality) && (quality != "0"))
      {
        Serial.println(F("A GPS fix was found!"));
        state = sendPosition() ? WAIT_FOR_SBD : WAIT;
      }
      else if (millis() - loopStartTime >= 5UL * 60UL * 1000UL)
      {
        Serial.println(F("Could not get GPS fix."));
        state = WAIT;
      }
    }
    break;

  case WAIT_FOR_SBD:
    // Check for the result of the SBD session. bufferedPoll calls sbdCallback when the session is complete
    myModule.bufferedPoll();
    if (!myModule.isSBDSessionInProgress())
    {
      if (myModule.getLastSBDSessionStatus() == IRIDIUM_9604_SUCCESS)
        Serial.println(F("Message sent!"));
      unsigned long elapsedSeconds = (millis() - loopStartTime) / 1000;
      if (elapsedSeconds < BEACON_INTERVAL)
      {
        Serial.print(F("Waiting for "));
        Serial.print(BEACON_INTERVAL - elapsedSeconds);
        Serial.println(F(" seconds"));
      }
      state = WAIT;
    }
    break;

  case WAIT:
    // Wait until it is time to send the next beacon. Your code can do other things here
    if (millis() - loopStartTime >= (1000UL * BEACON_INTERVAL))
    {
      Serial.println(F("Wake up!"));
      Serial.println(F("Beginning to listen for GPS traffic..."));
      loopStartTime = millis();
      state = WAIT_FOR_FIX;
    }
    break;
  }
}
