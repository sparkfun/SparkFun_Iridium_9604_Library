# SparkFun Iridium 9604: ESP-IDF Examples

These are ESP-IDF versions of all of the Arduino examples in the [examples](https://github.com/sparkfun/SparkFun_Iridium_9604_Library/blob/main/examples) folder. Each one is a complete ESP-IDF project, with the application in `main/main.cpp`. The library is C++, so the examples are C++ too, with `extern "C" void app_main()`.

To build, flash and monitor an example:

```
cd idf_examples/Satellite_Example1_GetIMEI
idf.py set-target esp32
idf.py menuconfig    # Optional: "Example Configuration" sets the UART, baud rate and GPIO pins (plus any example settings)
idf.py -p PORT flash monitor
```

Each example's `main/idf_component.yml` pulls in the library with `override_path: "../../../"`, so it builds against the library in this repository. (`override_path` is removed automatically when an example is downloaded from the ESP-IDF Component Registry.) Each example's `sdkconfig.defaults` sets `CONFIG_FREERTOS_HZ=1000`. This is recommended: it makes the library's short (1ms) delays true sleeps.

**Important:** ESP-IDF uses the directory name as the component name. The component is called `sparkfun_iridium_9604_library`, so the folder containing this repository must be called `sparkfun_iridium_9604_library` (all lower case) when you build these examples. Otherwise the build fails with: `Failed to resolve component 'sparkfun__sparkfun_iridium_9604_library' required by component 'main': unknown name`. If you cloned the repo, the folder is called `SparkFun_Iridium_9604_Library`; the Arduino Library Manager calls it `SparkFun_Iridium_9604`. Clone it again into a folder with the lower-case name, or rename it. To clone it:

```
git clone https://github.com/sparkfun/SparkFun_Iridium_9604_Library.git sparkfun_iridium_9604_library
```

Or, to rename it on Windows. If you cloned the repo, the new name differs from the old one only in case, so it takes two steps (via a temporary name):

```
cd C:\Users\<you>\Documents\Arduino\libraries
Rename-Item SparkFun_Iridium_9604_Library sparkfun_iridium_9604_library_tmp
Rename-Item sparkfun_iridium_9604_library_tmp sparkfun_iridium_9604_library
```

If the Library Manager installed it (as `SparkFun_Iridium_9604`), one step is enough:

```
Rename-Item SparkFun_Iridium_9604 sparkfun_iridium_9604_library
```

The Arduino IDE does not mind the lower-case name. This only affects building the examples from this repository: when you add the component from the Component Registry (`idf.py add-dependency`), the Component Manager names the folder for you.

## Connections and configuration

The user installs and configures the UART (`uart_driver_install()`, `uart_param_config()`, `uart_set_pin()`) and passes the port to `begin()`:

```
SFE_IRIDIUM_9604 myModule;  // Or SFE_IRIDIUM_9604 myModule(pwrOnGpio);
...
myModule.begin(UART_NUM_1, 115200);
```

Use an RX buffer of at least 2048 bytes. The examples use 4096 bytes, as NMEA URCs can arrive in bursts. The library changes the baud rate with `uart_set_baudrate()` if it needs to autobaud the module.

Every example has these settings in menuconfig, under "Example Configuration":

| Setting | Default | Notes |
| --- | --- | --- |
| UART port number | 1 | UART0 is usually the console |
| UART baud rate | 115200 | The library autobauds the module to this rate if required |
| UART TX GPIO | 17 | Connect to the 9604 RXD |
| UART RX GPIO | 16 | Connect to the 9604 TXD |
| UART RTS / CTS GPIO | -1 | Set both to enable hardware flow control |
| PWR_ON GPIO | -1 | -1 = not connected: power the module on manually. Satellite_Example5_Sleep needs this |

Some examples have extra settings (server names, API keys, tokens, ports etc.) in the same menu - see the table below and each example's README.md.

The examples print to the console with `printf`. Most wait for a key press before they start. The interactive examples read text from the console: the ESP-IDF monitor sends CR when you press Enter, which the examples accept. `using namespace SparkFun_Iridium_9604;` is used because the NMEA classes (`nmeaMessage`, `nmeaCallbackDataCommon_t`), `SfeIPAddress` etc. are inside the namespace. Text values (`sfe_string_t`) are `std::string` on ESP-IDF (`String` on Arduino): use `.c_str()` to print them with `printf`. IP addresses (`sfe_ip_address_t`) are `SfeIPAddress` on ESP-IDF (`IPAddress` on Arduino): use `.toString().c_str()` or `[0]` to `[3]`.

## LTE-M Examples

These examples are based on the original SARA-R5 examples can be used fully test the Iridium 9604 LTE-M communication methods.

The Iridium 9604 supports LTE Cat M1 cellular and Iridium satellite - but only one at a time. The cellular examples select the LTE Cat M1 radio access technology with `setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1)`. (If the RAT needs to be changed, setRAT reboots the module.)

| Example | What it does | Extra settings |
| --- | --- | --- |
| Example1_GNSS_RMC | Stores the NMEA RMC message in module memory (`setNMEAoutput("RMC", 1, IRIDIUM_9604_NMEA_OUTPUT_MEMORY)`) and polls it with `getNMEA` / `getNMEAfield` | |
| Example2_Identification | Prints the module and SIM identification, the satellite serial number and IMEI, and the RAT. Uses the SIM state URC callback | |
| Example3_NetworkInfo | Sets the MNO profile, prints the RSSI, registration status and PDP contexts | MNO profile |
| Example4_RegisterOperator | Scans for network operators and registers with the one you choose | MNO profile |
| Example5_ReceiveSMS | Prints new SMS messages. Deletes messages on request | |
| Example6_SendSMS | Sends an SMS. Enter the number and message on the console | |
| Example7_CheckPDPContext | Lists the PDP contexts. Checks the context used by the internal TCP/IP stack (AT+UDCONF=19, normally cid 1) is active, and prints its IP address. (The 9604 does not support the SARA-R5 data profiles: the following examples do the same check) | |
| Example8_Ping | Pings the server you enter on the console, using the ping URC callback | |
| Example9_ThingSpeak | HTTP POST to ThingSpeak, using the HTTP URC callback | ThingSpeak API key |
| Example10_SocketPingPong | TCP ping-pong between two modules - or with the TCP echo server in `Utils` - using the socket URC callbacks | Port |
| Example10_SocketPingPong_BinaryTCP | As Example10, with binary data and `setSocketReadCallbackPlus` | Port |
| Example10_SocketPingPong_MultipleTCP | As Example10, using 5 TCP sockets | Base port |
| Example10_SocketPingPong_MultipleUDP | Ping-pong with the UDP echo server in `Utils`, using 5 UDP sockets | Base port |
| Example11_Clock | Reads the module clock | |
| Example12_SetClockWithNTP | Sets the module clock from an NTP server, using a UDP socket | NTP server |
| Example13_AssistNowLiveOrbits | AssistNow Live Orbits with Thingstream Zero Touch Provisioning (ZTP): gets the chipcode, downloads the data over HTTPS and sends it to the internal GNSS (+UGUBX). Prints the Time To First Fix | ZTP token |
| Example14_AssistNowPredictiveOrbits | AssistNow Predictive Orbits (the replacement for AssistNow Offline) with Thingstream ZTP: sets the clock with NTP, downloads 3 days of data into the module file system (kept for later days), sends the time, the almanac and today's UBX-MGA-ANO messages to the internal GNSS (+UGUBX). Prints the Time To First Fix | ZTP token |
| Example15_GNSS_NTRIP_Caster_With_Callbacks | NTRIP client: pushes RTCM corrections from a caster to an external u-blox RTK GNSS (I2C). Uses socket and GNSS callbacks | Caster, mount point, credentials, I2C pins |
| Example16_GNSS_NTRIP_Caster__Polling | As Example15, using polling | Caster, mount point, credentials, I2C pins |
| Example17_ThingSpeak_MQTT | Publishes to, and subscribes to, a ThingSpeak channel using MQTT | MQTT credentials, channel ID |
| Example18_PassThru | Selects LTE Cat M1, then passes characters between the console and the module, so you can type AT commands | |

Examples 13 and 14 use the GNSS built-in to the Iridium 9604. Examples 15 and 16 need an external u-blox RTK GNSS (e.g. ZED-F9P) connected via I2C, and use the [SparkFun u-blox GNSS v4](https://github.com/sparkfun/SparkFun_u-blox_GNSS_v4) component (`sparkfun/sparkfun_u-blox_gnss_v4` in `main/idf_component.yml`). The Iridium 9604 and GNSS v4 libraries both have an `nmeaMessage` class: the Iridium 9604 one is inside namespace `SparkFun_Iridium_9604`; use `::nmeaMessage` for the GNSS v4 one.

## NMEA examples

The Iridium 9604's built-in GNSS can send any of DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST, GSV, RMC, VLW, VTG and ZDA as `+UUGNMEA` URCs (`setNMEAoutput(msgId, rate, IRIDIUM_9604_NMEA_OUTPUT_URC)` - AT+UGNMEA output 2), or store them in module memory (output 1) for polling with AT+UGNMEA?. Fields are read by name with `getNmeaMessageField()` / `getNmeaMessageFieldCallback()`. GSV has repeated blocks: use `getNmeaMessageBlockField()` / `getNmeaMessageBlockFieldCallback()`. Callbacks are called from `bufferedPoll()` (via `checkCallbacks()`), not from inside the URC processing.

| Example | Message(s) | Fields read |
| --- | --- | --- |
| NMEA_Example1_Callback_RMC | RMC (URC, every second) | `time`, `date`, `lat`, `NS`, `lon`, `EW` |
| NMEA_Example2_Callback_RMC_and_GLL | RMC and GLL (URCs), one callback | RMC: as Example1. GLL: `time`, `status`, `posMode`, `lat`, `NS`, `lon`, `EW` |
| NMEA_Example3_Callback_GSV | GSV (URC, every 2 seconds) | `xxGSV`, `signalId`. Per block: `svid`, `elv`, `az`, `cno` |
| NMEA_Example4_Callback_All_Messages | All 13 messages (URCs), one callback | A selection of each message's fields, including the GSA `svid1`-`svid12` |
| NMEA_Example5_Polling_GGA_and_ZDA | GGA and ZDA (module memory, polled) | GGA: `time`, `lat`, `NS`, `lon`, `EW`, `quality`, `numSV`, `alt`. ZDA: `time`, `day`, `month`, `year` |

## GNSS examples

The Iridium 9604 contains a u-blox M10 GNSS. AT+UGUBX sends a UBX message to it - as hex - and returns its response: `sendUBX()` sends a message which is already in hex; `sendUBXmessage()` builds the message (class, ID, payload, checksum) and returns the response as bytes.

| Example | What it does | Extra settings |
| --- | --- | --- |
| GNSS_Example1_UBXMONVER | Polls UBX-MON-VER with `sendUBXmessage()` (AT+UGUBX). Prints the GNSS software and hardware versions (e.g. M10) and the extension strings: firmware version, protocol version and GNSS systems | |

Example13 uses Thingstream Zero Touch Provisioning (ZTP) and AssistNow Live Orbits: the legacy token-based AssistNow Online and Offline services reached End of Maintenance and End of Support on May 31st 2026. ZTP returns a "chipcode": credentials which are unique to the GNSS. Example13 runs ZTP every time, but it is beneficial to save the chipcode and repeat ZTP only if the AssistNow data request fails. The chipcode is a credential: save it securely, e.g. in encrypted NVS on the ESP32 (Preferences on Arduino-ESP32), not in plain text. Example14 uses ZTP and AssistNow Predictive Orbits (the replacement for AssistNow Offline: free, up to 14 days, GPS, Galileo and GLONASS). The library also supports the module's built-in (legacy, token-based) AssistNow client: `gpsAidingServerConf()` (AT+UGSRV), `gpsSetAiding()` (AT+UGPS=1,aid,systems), `gpsRequestAiding()` (AT+UGAOS) and `setGNSSAidingIndication()` / `setGNSSAidingCallback()` (AT+UGIND / +UUGIND). Example15 and Example16 need an external RTK GNSS: the M10's firmware does not support RTCM corrections.

## Satellite examples

Based on the [SparkFun IridiumSBD I2C Arduino Library](https://github.com/sparkfun/SparkFun_IridiumSBD_I2C_Arduino_Library) examples. These select the satellite RAT with `setRAT(IRIDIUM_9604_RAT_SATELLITE)`. **Sending messages uses credits!**

SBD sessions (+SBDIX) can take several minutes. By default the SBD methods (`sendSBDText`, `sendReceiveSBDBinary`, etc.) are blocking. Call `setSBDCallback()` to make them non-blocking: they return as soon as the session has started; `bufferedPoll()` watches for the +SBDIX result and calls the callback (with the status and the +SBDIX result) when the session is complete. While a session is in progress the module can not accept AT commands - the other methods return `IRIDIUM_9604_ERROR_SBD_BUSY`. Use `isSBDSessionInProgress()` and `getLastSBDSessionStatus()` in your loop, and `cancelSBDSession()` to cancel. Satellite_Example4, 5 and 8 use this approach.

| Example | What it does | Extra settings |
| --- | --- | --- |
| Satellite_Example1_GetIMEI | Prints the satellite serial number and IMEI (+USATSN), the cellular IMEI, the RAT, the satellite system information (+USATINFO) and the lock status (+CULK?) | |
| Satellite_Example2_CheckSignalQuality | Prints the satellite signal quality and service availability (+CIER / +CIEV URC callbacks) and the SBD registration status (+SBDREG?) | |
| Satellite_Example3_GetTime | The 9604 does not support -MSSTM: reads the time from the GNSS (ZDA), sets the module clock from it (+UGTMR) and prints the module clock | |
| Satellite_Example4_BasicSend | Sends "Hello, world!" (`sendSBDText`). Non-blocking: `setSBDCallback`, `bufferedPoll`, `isSBDSessionInProgress`; press a key to cancel (`cancelSBDSession`) | |
| Satellite_Example5_Sleep | Powers the module on, sends a message, powers it off (+CPWROFF), repeats. Non-blocking SBD session (`setSBDCallback`) | PWR_ON GPIO, interval |
| Satellite_Example6_SendReceive | Sends a binary message and retrieves any waiting MT messages (`sendReceiveSBDBinary`) | |
| Satellite_Example7_Ring | Waits for ring alerts (+SBDSX) and reads the message (+SBDIXA, +SBDR) | |
| Satellite_Example8_Beacon | Reads the position from the GNSS (GGA) and sends it at regular intervals. Non-blocking SBD session (`setSBDCallback`) | Interval |
| Satellite_Example9_PassThru | Passes characters between the console and the module, so you can type AT commands | |
| Satellite_Example10_LoopBack | Sends what you type to a RockBLOCK ("RB" + serial number) and prints any replies | RockBLOCK serial number |
| Satellite_Example11_AutoRegistration | Enables automatic registration (+SBDAREG) and prints the +AREG URCs | |
| Satellite_Example12_SVBeamCoordinates | Prints the SV and beam coordinates (+CIEV:3) | |
| Satellite_Example13_RFScan | Satellite RF scan (+RFSCAN) of all 252 channels. Enters a test mode: the module is reset afterwards | |
