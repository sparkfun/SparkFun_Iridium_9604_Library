//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

// Callback: pushGPGGA will be called when new GPGGA NMEA data arrives
// With the u-blox GNSS v4 library, all NMEA callbacks have the same signature:
// void callback(nmeaCallbackDataCommon_t *theData)
void pushGPGGA(nmeaCallbackDataCommon_t *theData)
{
  if (connectionOpen)
  {
    nmeaMessage *msg = myGNSS.getNmeaMessagePtr(theData);

    // The callback copy holds the complete NMEA sentence. Make sure it ends with \r\n
    const char *sentence = (const char *)(msg->_callbackStorage + ((uint32_t)msg->_callbackReadIndex * msg->_messageLength));
    String gga = String(sentence);
    gga.trim();
    gga += "\r\n";

    Serial.print(F("Pushing GGA to server: "));
    Serial.print(gga);

    //Push our current GGA sentence to caster
    myModule.socketWrite(socketNum, gga);
  }
}

//=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

// Callback: printPVTdata will be called when new NAV PVT data arrives
// With the u-blox GNSS v4 library, all UBX callbacks have the same signature:
// void callback(ubxCallbackDataCommon_t *theData)
// The fields are extracted by name. See the GNSS v4 ubxMessages/ubxNAVPVT.h for the field names
void printPVTdata(ubxCallbackDataCommon_t *theData)
{
  ubxMessage *msg = myGNSS.getUbxMessagePtr(theData);

  double latitude = myGNSS.getUbxMessageFieldCallback(msg, "lat"); // Print the latitude
  Serial.print(F("Lat: "));
  Serial.print(latitude / 10000000.0, 7);

  double longitude = myGNSS.getUbxMessageFieldCallback(msg, "lon"); // Print the longitude
  Serial.print(F("  Long: "));
  Serial.print(longitude / 10000000.0, 7);

  double altitude = myGNSS.getUbxMessageFieldCallback(msg, "hMSL"); // Print the height above mean sea level
  Serial.print(F("  Height: "));
  Serial.print(altitude / 1000.0, 3);

  uint8_t fixType = (uint8_t)myGNSS.getUbxMessageFieldCallback(msg, "fixType"); // Print the fix type
  Serial.print(F("  Fix: "));
  Serial.print(fixType);
  if (fixType == 0)
    Serial.print(F(" (None)"));
  else if (fixType == 1)
    Serial.print(F(" (Dead Reckoning)"));
  else if (fixType == 2)
    Serial.print(F(" (2D)"));
  else if (fixType == 3)
    Serial.print(F(" (3D)"));
  else if (fixType == 4)
    Serial.print(F(" (GNSS + Dead Reckoning)"));
  else if (fixType == 5)
    Serial.print(F(" (Time Only)"));
  else
    Serial.print(F(" (UNKNOWN)"));

  uint8_t carrSoln = (uint8_t)myGNSS.getUbxMessageFieldCallback(msg, "carrSoln"); // Print the carrier solution
  Serial.print(F("  Carrier Solution: "));
  Serial.print(carrSoln);
  if (carrSoln == 0)
    Serial.print(F(" (None)"));
  else if (carrSoln == 1)
    Serial.print(F(" (Floating)"));
  else if (carrSoln == 2)
    Serial.print(F(" (Fixed)"));
  else
    Serial.print(F(" (UNKNOWN)"));

  uint32_t hAcc = (uint32_t)myGNSS.getUbxMessageFieldCallback(msg, "hAcc"); // Print the horizontal accuracy estimate
  Serial.print(F("  Horizontal Accuracy Estimate: "));
  Serial.print(hAcc);
  Serial.print(F(" (mm)"));

  Serial.println();
}
