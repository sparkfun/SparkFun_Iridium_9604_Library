# SparkFun Iridium 9604: Arduino Examples

Open these from the Arduino IDE: File \ Examples \ SparkFun Iridium 9604. The examples connect to the Iridium 9604 using `Serial1` (change `#define moduleSerial Serial1` if required). On STM32 boards, where the STM32duino core only creates the generic `Serial` by default, the examples create a serial port on USART1 (using your board's default USART1 pins) instead and print to `Serial` at 115200 baud. SoftwareSerial is not supported. Most wait for a key press before they start. The interactive examples read text from the Serial Monitor: set the line ending to Newline.

The ESP-IDF versions of these examples are in [idf_examples](../idf_examples).

## The original SARA-R5 examples

The Iridium 9604 supports LTE Cat M1 cellular and Iridium satellite - but only one at a time. The cellular examples select the LTE Cat M1 radio access technology with `setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1)`. (If the RAT needs to be changed, setRAT reboots the module.)

| Example | What it does | Settings in the sketch |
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
| Example10_SocketPingPong | TCP ping-pong between two modules, using the socket URC callbacks | Port |
| Example10_SocketPingPong_BinaryTCP | As Example10, with binary data and `setSocketReadCallbackPlus` | Port |
| Example10_SocketPingPong_MultipleTCP | As Example10, using 5 TCP sockets | Base port |
| Example10_SocketPingPong_MultipleUDP | Ping-pong using 5 UDP sockets | Base port |
| Example11_Clock | Reads the module clock | |
| Example12_AssistNowOnline | Downloads u-blox AssistNow Online data via HTTP and pushes it to an external u-blox GNSS (I2C) | AssistNow token, I2C pins |
| Example13_SetClockWithNTP | Sets the module clock from an NTP server, using a UDP socket | NTP server |
| Example14_AssistNowOffline | Downloads u-blox AssistNow Offline data via HTTP and pushes today's data to an external u-blox GNSS (I2C) | AssistNow token, I2C pins |
| Example15_GNSS_NTRIP_Caster_With_Callbacks | NTRIP client: pushes RTCM corrections from a caster to an external u-blox RTK GNSS (I2C). Uses socket and GNSS callbacks | Caster, mount point, credentials, I2C pins |
| Example16_GNSS_NTRIP_Caster__Polling | As Example15, using polling | Caster, mount point, credentials, I2C pins |
| Example17_ThingSpeak_MQTT | Publishes to, and subscribes to, a ThingSpeak channel using MQTT | MQTT credentials, channel ID |
| Example18_PassThru | Selects LTE Cat M1, then passes characters between the console and the module, so you can type AT commands | |

Examples 12, 14, 15 and 16 also need the [SparkFun u-blox GNSS v4](https://github.com/sparkfun/SparkFun_u-blox_GNSS_v4) library (http://librarymanager/All#SparkFun_u-blox_GNSS_v4). Put your AssistNow token or NTRIP caster details in each example's `secrets.h`. The Iridium 9604 and GNSS v4 libraries both have an `nmeaMessage` class: the Iridium 9604 one is inside namespace `SparkFun_Iridium_9604`.

## NMEA examples

The Iridium 9604's built-in GNSS can send any of DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST, GSV, RMC, VLW, VTG and ZDA as `+UUGNMEA` URCs (`setNMEAoutput(msgId, rate, IRIDIUM_9604_NMEA_OUTPUT_URC)` - AT+UGNMEA output 2), or store them in module memory (output 1) for polling with AT+UGNMEA?. Fields are read by name with `getNmeaMessageField()` / `getNmeaMessageFieldCallback()`. GSV has repeated blocks: use `getNmeaMessageBlockField()` / `getNmeaMessageBlockFieldCallback()`. Callbacks are called from `bufferedPoll()` (via `checkCallbacks()`), not from inside the URC processing.

| Example | Message(s) | Fields read |
| --- | --- | --- |
| NMEA_Example1_Callback_RMC | RMC (URC, every second) | `time`, `date`, `lat`, `NS`, `lon`, `EW` |
| NMEA_Example2_Callback_RMC_and_GLL | RMC and GLL (URCs), one callback | RMC: as Example1. GLL: `time`, `status`, `posMode`, `lat`, `NS`, `lon`, `EW` |
| NMEA_Example3_Callback_GSV | GSV (URC, every 2 seconds) | `xxGSV`, `signalId`. Per block: `svid`, `elv`, `az`, `cno` |
| NMEA_Example4_Callback_All_Messages | All 13 messages (URCs), one callback | A selection of each message's fields, including the GSA `svid1`-`svid12` |
| NMEA_Example5_Polling_GGA_and_ZDA | GGA and ZDA (module memory, polled) | GGA: `time`, `lat`, `NS`, `lon`, `EW`, `quality`, `numSV`, `alt`. ZDA: `time`, `day`, `month`, `year` |

## Satellite examples

Based on the [SparkFun IridiumSBD I2C Arduino Library](https://github.com/sparkfun/SparkFun_IridiumSBD_I2C_Arduino_Library) examples. These select the satellite RAT with `setRAT(IRIDIUM_9604_RAT_SATELLITE)`. **Sending messages uses credits!**

SBD sessions (+SBDIX) can take several minutes. By default the SBD methods (`sendSBDText`, `sendReceiveSBDBinary`, etc.) are blocking. Call `setSBDCallback()` to make them non-blocking: they return as soon as the session has started; `bufferedPoll()` watches for the +SBDIX result and calls the callback (with the status and the +SBDIX result) when the session is complete. While a session is in progress the module can not accept AT commands - the other methods return `IRIDIUM_9604_ERROR_SBD_BUSY`. Use `isSBDSessionInProgress()` and `getLastSBDSessionStatus()` in your loop, and `cancelSBDSession()` to cancel. Satellite_Example4, 5 and 8 use this approach.

| Example | What it does | Settings in the sketch |
| --- | --- | --- |
| Satellite_Example1_GetIMEI | Prints the satellite serial number and IMEI (+USATSN), the cellular IMEI, the RAT, the satellite system information (+USATINFO) and the lock status (+CULK?) | |
| Satellite_Example2_CheckSignalQuality | Prints the satellite signal quality and service availability (+CIER / +CIEV URC callbacks) and the SBD registration status (+SBDREG?) | |
| Satellite_Example3_GetTime | The 9604 does not support -MSSTM: reads the time from the GNSS (ZDA), sets the module clock from it (+UGTMR) and prints the module clock | |
| Satellite_Example4_BasicSend | Sends "Hello, world!" (`sendSBDText`). Non-blocking: `setSBDCallback`, `bufferedPoll`, `isSBDSessionInProgress`; press a key to cancel (`cancelSBDSession`) | |
| Satellite_Example5_Sleep | Powers the module on, sends a message, powers it off (+CPWROFF), repeats. Non-blocking SBD session (`setSBDCallback`) | PWR_ON pin, interval |
| Satellite_Example6_SendReceive | Sends a binary message and retrieves any waiting MT messages (`sendReceiveSBDBinary`) | |
| Satellite_Example7_Ring | Waits for ring alerts (+SBDSX) and reads the message (+SBDIXA, +SBDR) | |
| Satellite_Example8_Beacon | Reads the position from the GNSS (GGA) and sends it at regular intervals. Non-blocking SBD session (`setSBDCallback`) | Interval |
| Satellite_Example9_PassThru | Passes characters between the console and the module, so you can type AT commands | |
| Satellite_Example10_LoopBack | Sends what you type to a RockBLOCK ("RB" + serial number) and prints any replies | RockBLOCK serial number |
| Satellite_Example11_AutoRegistration | Enables automatic registration (+SBDAREG) and prints the +AREG URCs | |
| Satellite_Example12_SVBeamCoordinates | Prints the SV and beam coordinates (+CIEV:3) | |
| Satellite_Example13_RFScan | Satellite RF scan (+RFSCAN) of all 252 channels. Enters a test mode: the module is reset afterwards | |
