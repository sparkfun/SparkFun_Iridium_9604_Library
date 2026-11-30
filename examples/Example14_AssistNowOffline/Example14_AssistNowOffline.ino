/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * u-blox AssistNow Offline - using the Iridium 9604's internal GNSS
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: January 8th 2021
 *
 * The Iridium 9604 contains a u-blox M10 GNSS. The module can download an AssistNow Offline file from the u-blox
 * (Trident IoT) server over its LTE-M data connection and store it. AssistNow Offline data is valid for up to 5 weeks.
 * When AssistNow Offline aiding is enabled, the module loads the data for the current date into the GNSS.
 * This reduces the Time To First Fix. The GNSS also needs the time, so the module's clock must be correct.
 *
 * This example:
 *   * Sets the module's clock using NTP (see Iridium_9604_NTP.ino)
 *   * Configures the AssistNow server and token (AT+UGSRV)
 *   * Enables the assisted GNSS indication URC (AT+UGIND) and sets a callback for it (+UUGIND)
 *   * Downloads the AssistNow Offline file into the module (AT+UGAOS=2)
 *   * Optionally cold-starts the GNSS (UBX-CFG-RST, sent with AT+UGUBX), so it forgets its ephemeris, almanac etc.
 *   * Enables AssistNow Offline aiding (AT+UGPS=1,2,<systems>)
 *   * Polls the NMEA GGA message once per second and prints the Time To First Fix (TTFF)
 *
 * Set useAssistNow to false to see how long the first fix takes without AssistNow.
 * You only need to download the file once every few weeks. Set downloadFile to false to use the stored file.
 *
 * For privacy, this example does not print the position. It only prints the fix quality, the number of
 * satellites in use and the HDOP.
 *
 * The Iridium 9604 uses the PDP context set by AT+UDCONF=19 (normally cid 1), which the network activates during
 * the LTE attach. The code checks it is active. (Example7_CheckPDPContext shows the details.)
 *
 * You will need an AssistNow token. Update secrets.h with your AssistNow token string.
 * See the AssistNow README for more details: https://github.com/sparkfun/SparkFun_u-blox_GNSS_v4
 *
 * The data download needs the LTE-M connection. The GNSS needs a clear view of the sky (or a good antenna).
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

#include "secrets.h" // Update secrets.h with your AssistNow token string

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
// Change the pin number if required.
//SFE_IRIDIUM_9604 myModule(34);

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// If you have access to the Iridium 9604's RESET_N pin, you can pass that to the library too
// allowing it to do an emergency shutdown if required.
// Change the pin numbers if required.
//SFE_IRIDIUM_9604 myModule(34, 35); // PWR_ON, RESET_N

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

const bool useAssistNow = true; // Set this to false to see how long the first fix takes without AssistNow
const bool coldStart = true;    // Set this to false to keep the GNSS's existing ephemeris, almanac, position and time
const bool downloadFile = true; // Set this to false to use the AssistNow Offline file already stored in the module

// The GNSS systems to use. Cast the sum
const IRIDIUM_9604_gnss_system_t gnssSystems = (IRIDIUM_9604_gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_SBAS | GNSS_SYSTEM_GALILEO);

unsigned long startTime; // The time the TTFF measurement started (millis)
bool firstFix = false;   // Becomes true when the first fix arrives

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

// processGNSSAidingIndication is called when the +UUGIND URC arrives
// aidMode 0: result contains the active GNSS systems
// Otherwise: aidMode is the aiding mode (2 = AssistNow Offline) and result is the result code (0 = no error)
void processGNSSAidingIndication(int aidMode, int result)
{
  Serial.println();
  if (aidMode == 0)
  {
    Serial.print(F("GNSS aiding indication: the active GNSS systems are: "));
    Serial.println(result);
  }
  else
  {
    Serial.print(F("GNSS aiding indication: aiding mode "));
    Serial.print(aidMode);
    if (aidMode == 1) Serial.print(F(" (local aiding)"));
    else if (aidMode == 2) Serial.print(F(" (AssistNow Offline)"));
    else if (aidMode == 4) Serial.print(F(" (AssistNow Online)"));
    else if (aidMode == 8) Serial.print(F(" (AssistNow Autonomous)"));
    Serial.print(F(" result: "));
    Serial.print(result);
    if (result == 0) Serial.print(F(" (no error)"));
    else if (result == 16) Serial.print(F(" (authentication token missing)"));
    Serial.println();
  }
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

void setup()
{
  String currentOperator = "";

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

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  //myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on Serial

  // Initialize the Iridium 9604
  if (myModule.begin(moduleSerial, 115200) )
  {
    Serial.println(F("Iridium 9604 connected!"));
  }
  else
  {
    Serial.println(F("Unable to communicate with the Iridium 9604."));
    Serial.println(F("Manually power-on the Iridium 9604 and try again."));
    while (1) ; // Loop forever on fail
  }

  // The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only one at a time.
  // This example needs LTE Cat M1. setRAT does nothing if LTE Cat M1 is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds.)
  if (myModule.setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the LTE Cat M1 radio access technology! Freezing..."));
    while (1)
      ; // Do nothing more
  }
  Serial.println();

  // First check to see if we're connected to an operator:
  if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Connected to: "));
    Serial.println(currentOperator);
  }
  else
  {
    Serial.print(F("The Iridium 9604 is not yet connected to an operator. Please use the previous examples to connect. Or wait and retry. Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // The Iridium 9604 does not support the SARA-R5's AT+UPSD / AT+UPSDA data profiles. Its internal TCP/IP stack uses
  // the PDP (Packet Data Protocol) context set by AT+UDCONF=19 (cid 1 - the default EPS bearer), which the network
  // activates during the LTE attach. Check that PDP context is active - and activate it if it is not
  int pdpCid = 1;
  if (myModule.getDefaultPDPcontext(&pdpCid) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: getDefaultPDPcontext failed. Assuming PDP context 1"));
  bool pdpActive = false;
  if ((myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS) || !pdpActive)
  {
    Serial.print(F("Activating PDP context "));
    Serial.println(pdpCid);
    if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("activatePDPcontext failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  //Get the time from an NTP server and use it to set the clock. See Iridium_9604_NTP.ino
  uint8_t y, mo, d, h, min, s;
  bool success = getNTPTime(&y, &mo, &d, &h, &min, &s);
  if (!success)
  {
    Serial.println(F("getNTPTime failed! Freezing..."));
    while (1)
      ; // Do nothing more
  }

  //Set the Iridium 9604's RTC. Set the time zone to zero so the clock uses UTC
  if (myModule.setClock(y, mo, d, h, min, s, 0) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("setClock failed! Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // Read and print the clock as a String
  Serial.print(F("The UTC time is: "));
  String theTime = myModule.clock();
  Serial.println(theTime);

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  // Enable the assisted GNSS indication URC (+UUGIND) and set the callback for it
  myModule.setGNSSAidingCallback(&processGNSSAidingIndication);
  if (myModule.setGNSSAidingIndication(true) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: setGNSSAidingIndication failed!"));

  // Configure the AssistNow server (AT+UGSRV):
  //  The primary and secondary servers are nullptr: the module keeps its stored (factory-programmed) servers
  //  days 14: the AssistNow Offline data is valid for 14 days. (Allowed values: 1, 2, 3, 5, 7, 10 and 14.)
  //    (days overrides period: the period (4 weeks) is ignored)
  //  resolution 1: one set of data for every day
  //  GNSS types 5: GPS + Galileo
  //  mode 2 and data type 15: these are for AssistNow Online (see Example13)
  if (myModule.gpsAidingServerConf(nullptr, nullptr, myAssistNowToken, 14, 4, 1, 5, 2, 15) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("gpsAidingServerConf failed! Freezing..."));
    while (1)
      ; // Do nothing more
  }

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  if (useAssistNow && downloadFile)
  {
    // Download the AssistNow Offline file into the module (AT+UGAOS=2). The command returns when the data is valid
    // or an error occurs. The +UUGIND URC reports the result too. The file is stored in the module.
    Serial.println(F("Downloading the AssistNow Offline file. This can take a while..."));
    unsigned long downloadStart = millis();
    if (myModule.gpsRequestAiding(GNSS_AIDING_REQUEST_ASSISTNOW_OFFLINE) != IRIDIUM_9604_SUCCESS)
      Serial.println(F("Warning: gpsRequestAiding failed!"));
    else
    {
      Serial.print(F("The AssistNow Offline download took "));
      Serial.print((millis() - downloadStart) / 1000.0, 1);
      Serial.println(F(" seconds"));
    }
  }

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  // Turn the GNSS on, with no aiding. The NMEA messages are sent to the UART which started the GNSS (with AT+UGPS)
  // On the Iridium 9604, the GNSS may already be on: the satellite stack uses it to find its location.
  // gpsSetAiding does nothing if the GNSS is already on with the same aiding mode and systems
  if (myModule.gpsSetAiding(GNSS_AIDING_MODE_NONE, gnssSystems) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("gpsSetAiding failed! Freezing..."));
    while (1)
      ; // Do nothing more
  }

  if (coldStart)
  {
    // Cold-start the GNSS: send UBX-CFG-RST (class 0x06, ID 0x04) with AT+UGUBX
    // navBbrMask 0xFFFF: clear everything (ephemeris, almanac, health, ionosphere, position, clock drift, time ...)
    // resetMode 0x02: controlled software reset (GNSS only)
    // UBX-CFG-RST is not acknowledged, so there is no response
    const uint8_t cfgRst[] = {0xFF, 0xFF, 0x02, 0x00};
    Serial.println(F("Cold-starting the GNSS"));
    if (myModule.sendUBXmessage(0x06, 0x04, cfgRst, sizeof(cfgRst)) != IRIDIUM_9604_SUCCESS)
      Serial.println(F("Warning: the cold start (UBX-CFG-RST) failed!"));
    delay(1000); // Give the GNSS time to restart
  }

  startTime = millis(); // Start the TTFF measurement

  //=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

  if (useAssistNow)
  {
    // Enable AssistNow Offline aiding. The aiding mode can be changed without powering off the GNSS.
    // The module loads the stored AssistNow Offline data into the GNSS
    Serial.println(F("Enabling AssistNow Offline aiding"));
    if (myModule.gpsSetAiding(GNSS_AIDING_MODE_ASSISTNOW_OFFLINE, gnssSystems) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("gpsSetAiding (AssistNow Offline) failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }
  else
  {
    Serial.println(F("Not using AssistNow"));
  }

  // Enable the NMEA GGA message: one message per navigation solution (rate 1); save it in the module's memory buffer
  if (myModule.setNMEAoutput("GGA", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: setNMEAoutput GGA failed!"));

  Serial.println(F("Waiting for the first fix..."));
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

void loop()
{
  myModule.bufferedPoll(); // Process any URCs (+UUGIND)

  // getNMEA reads the module's NMEA memory buffer (AT+UGNMEA?)
  if (myModule.getNMEA("GGA"))
  {
    nmeaMessage *msg = myModule.getNmeaMessageByName("GGA");

    // For privacy, the position is not printed
    String quality = myModule.getNmeaMessageField(msg, "quality"); // 0 = no fix, 1 = GNSS fix, 2 = DGNSS (SBAS) fix, 6 = estimated
    String numSV = myModule.getNmeaMessageField(msg, "numSV");
    String hdop = myModule.getNmeaMessageField(msg, "HDOP");

    Serial.print(F("Time: "));
    Serial.print((millis() - startTime) / 1000.0, 1);
    Serial.print(F("s  Fix quality: "));
    Serial.print(quality.length() > 0 ? quality : String("0"));
    Serial.print(F("  Satellites: "));
    Serial.print(numSV.length() > 0 ? numSV : String("0"));
    Serial.print(F("  HDOP: "));
    Serial.println(hdop.length() > 0 ? hdop : String("-"));

    if ((!firstFix) && ((quality == "1") || (quality == "2")))
    {
      firstFix = true;
      Serial.println();
      Serial.print(F("Time To First Fix: "));
      Serial.print((millis() - startTime) / 1000.0, 1);
      Serial.print(F(" seconds"));
      if (useAssistNow)
        Serial.println(F(" (with AssistNow Offline)"));
      else
        Serial.println(F(" (without AssistNow)"));
      Serial.println();
    }
  }

  delay(1000);
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
