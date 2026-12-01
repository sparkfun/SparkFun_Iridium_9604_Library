# SparkFun Iridium 9604: Arduino Examples

Open these from the Arduino IDE: File \ Examples \ SparkFun Iridium 9604. The examples connect to the Iridium 9604 using `Serial1` (change `#define moduleSerial Serial1` if required). On STM32 boards, where the STM32duino core only creates the generic `Serial` by default, the examples create a serial port on USART1 (using your board's default USART1 pins) instead and print to `Serial` at 115200 baud. SoftwareSerial is not supported. Most wait for a key press before they start. The interactive examples read text from the Serial Monitor (or a terminal such as Tera Term) and expect each entry to end with a Carriage Return: set the Serial Monitor line ending to Carriage Return (Both NL & CR also works).

The ESP-IDF versions of these examples are in [idf_examples](../idf_examples).

## LTE-M Examples

These examples are based on the original SARA-R5 examples can be used fully test the Iridium 9604 LTE-M communication methods.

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

Examples 13 and 14 use the GNSS built-in to the Iridium 9604. Examples 15 and 16 need an external u-blox RTK GNSS (e.g. ZED-F9P) connected via I2C, and the [SparkFun u-blox GNSS v4](https://github.com/sparkfun/SparkFun_u-blox_GNSS_v4) library (http://librarymanager/All#SparkFun_u-blox_GNSS_v4). Put your ZTP token or NTRIP caster details in each example's `secrets.h`. The Iridium 9604 and GNSS v4 libraries both have an `nmeaMessage` class: the Iridium 9604 one is inside namespace `SparkFun_Iridium_9604`.

## Packet Data Protocol

Examples 7 to 17 use the cellular data connection: the Packet Data Protocol (PDP) context. The 9604 does not support the SARA-R5's u-blox data profiles (AT+UPSD / AT+UPSDA / AT+UPSND). Its internal TCP/IP stack - sockets, ping, DNS, HTTP and MQTT - uses the PDP context set by AT+UDCONF=19, which is normally cid 1: the default EPS bearer, which the network activates when the module attaches to LTE. Each example checks that context before it starts:

* `getDefaultPDPcontext()` (AT+UDCONF=19) reads which context the TCP/IP stack uses
* `getPDPcontextState()` (AT+CGACT?) checks it is active. If not, `activatePDPcontext()` (AT+CGACT=1) activates it
* `getPDPaddress()` (AT+CGPADDR) reads the module's IP address

Register on a network first (Example3 and Example4). The cellular examples select the LTE Cat M1 RAT if required.

Most mobile operators give the module a private IP address (e.g. 10.x.x.x), behind their network address translation (NAT). Outgoing connections work, but incoming connections from the internet can not reach the module.

| Example | What it tests | What you need |
| --- | --- | --- |
| Example7_CheckPDPContext | Lists the PDP contexts (AT+CGDCONT?). Checks the TCP/IP stack's context: AT+UDCONF=19, AT+CGACT?, AT+CGACT=1 if needed, AT+CGPADDR | A network registration |
| Example8_Ping | DNS and ping: AT+UPING, and the +UUPING results via `setPingCallback` | A server name or IP address to ping |
| Example9_ThingSpeak | HTTP: AT+UHTTP (server, no TLS), an HTTP POST (AT+UHTTPC), the +UUHTTPCR result via `setHTTPCommandCallback`, AT+UHTTPER, and reading the server's response from the module's file system (AT+ULSTFILE / AT+URDFILE) | A ThingSpeak channel and its Write API Key |
| Example10_SocketPingPong | TCP sockets: AT+USOCR, AT+USOCO, AT+USOWR, AT+USORD, the +UUSORD data URC via `setSocketReadCallback`, AT+USOCTL (socket parameters) and AT+USOCL. "Ping" connects; "Pong" listens (AT+USOLI) | A second module - or the TCP echo server in `Utils` (see below) |
| Example10_SocketPingPong_BinaryTCP | As Example10, with binary data (including 0x00 bytes) and `setSocketReadCallbackPlus` | As Example10 |
| Example10_SocketPingPong_MultipleTCP | Five TCP sockets at once, on consecutive ports. The "Ping" leaves its sockets open: the remote end closes them when it times out, which tests the +UUSOCL socket close URC (`setSocketCloseCallback`) | As Example10. The echo server listens on 5 ports |
| Example10_SocketPingPong_MultipleUDP | Five UDP sockets, with binary data: AT+USOST (send to), and AT+USORF (receive from - with the sender's IP address and port) | The UDP echo server in `Utils` (see below) |
| Example12_SetClockWithNTP | A UDP socket to an NTP server (AT+USOST / AT+USORF), then sets the module clock (AT+CCLK) | An NTP server (the default is pool.ntp.org) |
| Example13_AssistNowLiveOrbits | HTTPS (AT+USECPRF with SNI, AT+UHTTP secure), an HTTPS POST of a JSON file (ZTP) and an HTTPS GET (AssistNow Live Orbits) into the file system, then UBX messages to the GNSS (AT+UGUBX) | A Thingstream AssistNow Device Profile (ZTP token) |
| Example14_AssistNowPredictiveOrbits | NTP (as Example12), ZTP and an HTTPS GET of AssistNow Predictive Orbits into the file system (kept, and re-used on later days), then the time, the almanac and today's UBX-MGA-ANO messages to the GNSS (AT+UGUBX) | A Thingstream AssistNow Device Profile (ZTP token) |
| Example15_GNSS_NTRIP_Caster_With_Callbacks | A long-running TCP socket to an NTRIP caster, read via the socket read and close callbacks. The RTCM corrections are pushed to an external u-blox RTK GNSS | An NTRIP caster login and an RTK GNSS board |
| Example16_GNSS_NTRIP_Caster__Polling | As Example15, polling the socket (AT+USORD) instead of using callbacks | As Example15 |
| Example17_ThingSpeak_MQTT | MQTT: AT+UMQTT (client ID, credentials, server), connect, subscribe, publish, read, and the +UUMQTTC results via `setMQTTCommandCallback` | ThingSpeak MQTT device credentials and a channel ID |

### Using the Python echo servers in Utils

The `Utils` folder contains two Python 3 echo servers, which let you test the Example10s with one module. They send back whatever they receive: the 9604 sends "Ping", gets "Ping" back and replies "Pong", gets "Pong" back and replies "Ping", and so on.

| Server | For | Default ports |
| --- | --- | --- |
| [Multi_TCP_Echo.py](../Utils/Multi_TCP_Echo.py) | Example10_SocketPingPong, _BinaryTCP and _MultipleTCP. Choose "Ping" | TCP 1200-1204 |
| [Multi_UDP_Echo.py](../Utils/Multi_UDP_Echo.py) | Example10_SocketPingPong_MultipleUDP | UDP 1200-1204 |

1. Install Python 3 on your computer. No extra packages are needed.
2. Find your computer's local IP address (usually 192.168.x.x; on Windows, run `ipconfig`).
3. Log in to your router. In its Port Forwarding (or Virtual Server) settings, forward the ports to your computer's local IP address: TCP 1200 for Example10_SocketPingPong and _BinaryTCP; TCP 1200-1204 for _MultipleTCP; UDP 1200-1204 for _MultipleUDP. (Or forward 1200-1204 for both TCP and UDP.) If you change `TCP_PORT`, `TCP_PORT_BASE`, `UDP_PORT_BASE` or `numConnections` in the sketch, change the ports to match.
4. Start the server from the `Utils` folder:
   * `python Multi_TCP_Echo.py --ports 1` for Example10_SocketPingPong and _BinaryTCP
   * `python Multi_TCP_Echo.py` for _MultipleTCP
   * `python Multi_UDP_Echo.py` for _MultipleUDP

   Allow Python through your computer's firewall if it asks. (On Windows, check the network profile: if your connection is set to Public, allow Public networks too.) Run `python Multi_TCP_Echo.py --help` for all the options. Press Ctrl-C to stop the server.
5. Find your public IP address: search for "what is my IP address".
6. Run the example, choose "Ping" (the TCP examples), and enter your public IP address when asked.

The server logs each connection and each message, as text or HEX. The TCP server closes a connection when the client closes it, when it receives "quit", or after 30 seconds without data (`--timeout`).

If the router's WAN address is different from the public address the search gives (e.g. 100.64.x.x or 10.x.x.x), your broadband provider also uses NAT, and port forwarding will not work.

**Security:** port forwarding exposes the server to the whole internet, not only to your Iridium 9604. Only forward the ports while you are testing, and delete the forwarding rule when you are done. Use `--allow` to accept only your mobile operator's addresses (the server logs the address each connection comes from). The servers only echo data back: they never execute, store or forward anything they receive.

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

| Example | What it does | Settings in the sketch |
| --- | --- | --- |
| GNSS_Example1_UBXMONVER | Polls UBX-MON-VER with `sendUBXmessage()` (AT+UGUBX). Prints the GNSS software and hardware versions (e.g. M10) and the extension strings: firmware version, protocol version and GNSS systems | |

Example13 uses Thingstream Zero Touch Provisioning (ZTP) and AssistNow Live Orbits: the legacy token-based AssistNow Online and Offline services reached End of Maintenance and End of Support on May 31st 2026. ZTP returns a "chipcode": credentials which are unique to the GNSS. Example13 runs ZTP every time, but it is beneficial to save the chipcode and repeat ZTP only if the AssistNow data request fails. The chipcode is a credential: save it securely, e.g. in encrypted NVS on the ESP32 (Preferences on Arduino-ESP32), not in plain text. Example14 uses ZTP and AssistNow Predictive Orbits (the replacement for AssistNow Offline: free, up to 14 days, GPS, Galileo and GLONASS). The library also supports the module's built-in (legacy, token-based) AssistNow client: `gpsAidingServerConf()` (AT+UGSRV), `gpsSetAiding()` (AT+UGPS=1,aid,systems), `gpsRequestAiding()` (AT+UGAOS) and `setGNSSAidingIndication()` / `setGNSSAidingCallback()` (AT+UGIND / +UUGIND). Example15 and Example16 need an external RTK GNSS: the M10's firmware does not support RTCM corrections.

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
