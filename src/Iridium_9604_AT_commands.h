/**
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Please see LICENSE.md for more details
 *
 * https://github.com/sparkfun/SparkFun_Iridium_9604_Library
 *
 * @file Iridium_9604_AT_commands.h
 *
 * The AT commands, URCs and responses used by the library.
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12. The commands have been cross-checked
 * against the Iridium 9604 AT commands manual (9604_AT, v1.5 BETA, 28 Jan 2026). Where a command used by
 * the SARA-R5 library is not documented in that manual, it is marked "[Not documented for the 9604]".
 * Those commands are retained - the 9604 firmware is derived from the SARA-R5 firmware and the manual
 * still refers to them - but they may not be supported.
 */

#pragma once

// ## Supported AT Commands
// ### General
const char IRIDIUM_9604_COMMAND_AT[] = "AT";           ///< AT "Test"
const char IRIDIUM_9604_COMMAND_ECHO[] = "E";          ///< Local Echo
const char IRIDIUM_9604_COMMAND_CMEE[] = "+CMEE";     ///< Report mobile termination error: 0 = ERROR; 1 = +CME ERROR: numeric; 2 = +CME ERROR: verbose
const char IRIDIUM_9604_COMMAND_MANU_ID[] = "+CGMI";   ///< Manufacturer identification
const char IRIDIUM_9604_COMMAND_MODEL_ID[] = "+CGMM";  ///< Model identification
const char IRIDIUM_9604_COMMAND_FW_VER_ID[] = "+CGMR"; ///< Firmware version identification
const char IRIDIUM_9604_COMMAND_SERIAL_NO[] = "+CGSN"; ///< Product serial number
const char IRIDIUM_9604_COMMAND_IMEI[] = "+GSN";       ///< IMEI identification (cellular IMEI. See +USATSN for the satellite IMEI)
const char IRIDIUM_9604_COMMAND_IMSI[] = "+CIMI";      ///< IMSI identification
const char IRIDIUM_9604_COMMAND_CCID[] = "+CCID";      ///< SIM CCID
const char IRIDIUM_9604_COMMAND_REQ_CAP[] = "+GCAP";   ///< Request capabilities list
// ### Control and status
const char IRIDIUM_9604_COMMAND_POWER_OFF[] = "+CPWROFF"; ///< Module switch off
const char IRIDIUM_9604_COMMAND_FUNC[] = "+CFUN";         ///< Functionality (reset, etc.)
const char IRIDIUM_9604_COMMAND_CLOCK[] = "+CCLK";        ///< Real-time clock
const char IRIDIUM_9604_COMMAND_AUTO_TZ[] = "+CTZU";      ///< Automatic time zone update
const char IRIDIUM_9604_COMMAND_TZ_REPORT[] = "+CTZR";    ///< Time zone reporting
// ### Network service
const char IRIDIUM_9604_COMMAND_CNUM[] = "+CNUM"; ///< Subscriber number
const char IRIDIUM_9604_SIGNAL_QUALITY[] = "+CSQ";       ///< Cellular only. In the satellite RAT, use +CIER / +CIEV
const char IRIDIUM_9604_EXT_SIGNAL_QUALITY[] = "+CESQ"; ///< The +CESQ command.
const char IRIDIUM_9604_OPERATOR_SELECTION[] = "+COPS"; ///< The +COPS command.
const char IRIDIUM_9604_REGISTRATION_STATUS[] = "+CREG"; ///< The +CREG command.
const char IRIDIUM_9604_EPSREGISTRATION_STATUS[] = "+CEREG"; ///< The +CEREG command.
const char IRIDIUM_9604_READ_OPERATOR_NAMES[] = "+COPN"; ///< The +COPN command.
const char IRIDIUM_9604_COMMAND_MNO[] = "+UMNOPROF"; ///< MNO (mobile network operator) Profile
const char IRIDIUM_9604_COMMAND_RAT[] = "+URAT";     ///< Radio Access Technology selection: 7 = LTE Cat M1, 10 = Satellite. New for the 9604
// ### SIM
const char IRIDIUM_9604_SIM_STATE[] = "+USIMSTAT"; ///< The +USIMSTAT command.
const char IRIDIUM_9604_COMMAND_SIMPIN[] = "+CPIN"; ///< SIM PIN
// ### SMS
const char IRIDIUM_9604_MESSAGE_FORMAT[] = "+CMGF";     ///< Set SMS message format
const char IRIDIUM_9604_SEND_TEXT[] = "+CMGS";          ///< Send SMS message
const char IRIDIUM_9604_NEW_MESSAGE_IND[] = "+CNMI";    ///< New [SMS] message indication
const char IRIDIUM_9604_PREF_MESSAGE_STORE[] = "+CPMS"; ///< Preferred message storage
const char IRIDIUM_9604_READ_TEXT_MESSAGE[] = "+CMGR";  ///< Read message
const char IRIDIUM_9604_DELETE_MESSAGE[] = "+CMGD";     ///< Delete message
// V24 control and V25ter (UART interface)
const char IRIDIUM_9604_FLOW_CONTROL[] = "&K";   ///< Flow control
const char IRIDIUM_9604_COMMAND_BAUD[] = "+IPR"; ///< Baud rate
// ### Packet switched data services
const char IRIDIUM_9604_MESSAGE_PDP_DEF[] = "+CGDCONT";            ///< PDP (Packet Data Protocol) context definition
const char IRIDIUM_9604_MESSAGE_PDP_CONTEXT_ACTIVATE[] = "+CGACT"; ///< Activates or deactivates the specified PDP context
const char IRIDIUM_9604_MESSAGE_PDP_ADDRESS[] = "+CGPADDR";         ///< Show the PDP address(es) of the specified PDP context
const char IRIDIUM_9604_MESSAGE_ENTER_PPP[] = "D"; ///< The ATD (dial) command - used to enter PPP mode.
// ### GPIO
const char IRIDIUM_9604_COMMAND_GPIO[] = "+UGPIOC"; ///< GPIO Configuration
// ### IP
const char IRIDIUM_9604_CREATE_SOCKET[] = "+USOCR";      ///< Create a new socket
const char IRIDIUM_9604_CLOSE_SOCKET[] = "+USOCL";       ///< Close a socket
const char IRIDIUM_9604_CONNECT_SOCKET[] = "+USOCO";     ///< Connect to server on socket
const char IRIDIUM_9604_WRITE_SOCKET[] = "+USOWR";       ///< Write data to a socket
const char IRIDIUM_9604_WRITE_UDP_SOCKET[] = "+USOST";   ///< Write data to a UDP socket
const char IRIDIUM_9604_READ_SOCKET[] = "+USORD";        ///< Read from a socket
const char IRIDIUM_9604_READ_UDP_SOCKET[] = "+USORF";    ///< Read UDP data from a socket
const char IRIDIUM_9604_LISTEN_SOCKET[] = "+USOLI";      ///< Listen for connection on socket
const char IRIDIUM_9604_GET_ERROR[] = "+USOER";          ///< Get last socket error.
const char IRIDIUM_9604_SOCKET_DIRECT_LINK[] = "+USODL"; ///< Set socket in Direct Link mode
const char IRIDIUM_9604_SOCKET_CONTROL[] = "+USOCTL";    ///< Query the socket parameters
const char IRIDIUM_9604_UD_CONFIGURATION[] = "+UDCONF";  ///< User Datagram Configuration
const char IRIDIUM_9604_SECURE_SOCKET[] = "+USOSEC";     ///< SSL/TLS/DTLS mode configuration
// ### Ping
const char IRIDIUM_9604_PING_COMMAND[] = "+UPING"; ///< Ping
// ### HTTP
const char IRIDIUM_9604_HTTP_PROFILE[] = "+UHTTP";          ///< Configure the HTTP profile. Up to 4 different profiles can be defined
const char IRIDIUM_9604_HTTP_COMMAND[] = "+UHTTPC";         ///< Trigger the specified HTTP command
const char IRIDIUM_9604_HTTP_PROTOCOL_ERROR[] = "+UHTTPER"; ///< Retrieves the error class and code of the latest HTTP operation on the specified HTTP profile.
// ### MQTT
const char IRIDIUM_9604_MQTT_NVM[] = "+UMQTTNV"; ///< The +UMQTTNV command.
const char IRIDIUM_9604_MQTT_PROFILE[] = "+UMQTT"; ///< The +UMQTT command.
const char IRIDIUM_9604_MQTT_COMMAND[] = "+UMQTTC"; ///< The +UMQTTC command.
const char IRIDIUM_9604_MQTT_PROTOCOL_ERROR[] = "+UMQTTER"; ///< The +UMQTTER command.
// ### FTP
const char IRIDIUM_9604_FTP_PROFILE[] = "+UFTP"; ///< The +UFTP command.
const char IRIDIUM_9604_FTP_COMMAND[] = "+UFTPC"; ///< The +UFTPC command.
const char IRIDIUM_9604_FTP_PROTOCOL_ERROR[] = "+UFTPER"; ///< The +UFTPER command.
// ### GNSS
const char IRIDIUM_9604_GNSS_POWER[] = "+UGPS";                   ///< GNSS power management configuration
const char IRIDIUM_9604_GNSS_ASSISTED_IND[] = "+UGIND";           ///< Assisted GNSS unsolicited indication
const char IRIDIUM_9604_GNSS_AIDING_REQUEST[] = "+UGAOS";         ///< GNSS aiding request (AssistNow download, local aiding upload / download)
const char IRIDIUM_9604_GNSS_UBX[] = "+UGUBX";                    ///< Send a UBX message to the GNSS (and return its response)
const char IRIDIUM_9604_GNSS_REQUEST_LOCATION[] = "+ULOC";        ///< Ask for localization information [Not documented for the 9604]
const char IRIDIUM_9604_GNSS_TIMER[] = "+UGTMR";                  ///< GNSS indications timer: AT+UGTMR sets the module clock (+CCLK) from the GNSS UTC time; AT+UGTMR=\<time_zone\> sets the time zone
const char IRIDIUM_9604_GNSS_NMEA[] = "+UGNMEA";                  ///< GNSS NMEA messages configuration. New for the 9604. Replaces +UGRMC
const char IRIDIUM_9604_GNSS_REQUEST_TIME[] = "+UTIME";           ///< Ask for time information from cellular modem (CellTime)
const char IRIDIUM_9604_GNSS_TIME_INDICATION[] = "+UTIMEIND";     ///< Time information request status unsolicited indication
const char IRIDIUM_9604_GNSS_TIME_CONFIGURATION[] = "+UTIMECFG";  ///< Sets time configuration
const char IRIDIUM_9604_GNSS_CONFIGURE_SENSOR[] = "+ULOCGNSS";    ///< Configure GNSS sensor
const char IRIDIUM_9604_GNSS_CONFIGURE_LOCATION[] = "+ULOCCELL";  ///< Configure cellular location sensor (CellLocate®) [Not documented for the 9604]
const char IRIDIUM_9604_AIDING_SERVER_CONFIGURATION[] = "+UGSRV"; ///< Configure aiding server (CellLocate®)
// ### File System
// TO DO: Add support for file tags. Default tag to USER
const char IRIDIUM_9604_FILE_SYSTEM_READ_FILE[] = "+URDFILE";     ///< Read a file
const char IRIDIUM_9604_FILE_SYSTEM_READ_BLOCK[] = "+URDBLOCK";   ///< Read a block from a file
const char IRIDIUM_9604_FILE_SYSTEM_DOWNLOAD_FILE[] = "+UDWNFILE"; ///< Download a file into the module
const char IRIDIUM_9604_FILE_SYSTEM_LIST_FILES[] = "+ULSTFILE";   ///< List of files, size of file, etc.
const char IRIDIUM_9604_FILE_SYSTEM_DELETE_FILE[] = "+UDELFILE";  ///< Delete a file
// ### Security
const char IRIDIUM_9604_SEC_PROFILE[] = "+USECPRF"; ///< Security profile configuration (referenced, but no dedicated section, in the 9604 manual)
const char IRIDIUM_9604_SEC_MANAGER[] = "+USECMNG"; ///< Certificate / key management (referenced, but no dedicated section, in the 9604 manual)
// ### Satellite (Iridium) - section 26 of the 9604 AT commands manual, plus the "Additional Commands Beta"
const char IRIDIUM_9604_SAT_SERIAL_NUMBER[] = "+USATSN";       ///< Satellite serial number and IMEI
const char IRIDIUM_9604_SAT_INFO[] = "+USATINFO";              ///< Satellite system information
const char IRIDIUM_9604_SAT_INDICATOR_EVENTS[] = "+CIER";      ///< Indicator event reporting (+CIEV URCs)
const char IRIDIUM_9604_SAT_UNLOCK[] = "+CULK";                ///< Unlock
const char IRIDIUM_9604_SBD_AUTO_REGISTRATION[] = "+SBDAREG";  ///< SBD: Automatic registration (+AREG URCs)
const char IRIDIUM_9604_SBD_CLEAR_BUFFERS[] = "+SBDD";         ///< SBD: Clear SBD message buffer(s)
const char IRIDIUM_9604_SBD_DETACH[] = "+SBDDET";              ///< SBD: Detach
const char IRIDIUM_9604_SBD_DELIVERY_SHORT_CODE[] = "+SBDDSC"; ///< SBD: Delivery short code
const char IRIDIUM_9604_SBD_SESSION[] = "+SBDI";               ///< SBD: Initiate an SBD session
const char IRIDIUM_9604_SBD_SESSION_EXTENDED[] = "+SBDIX";     ///< SBD: Initiate an SBD session extended
const char IRIDIUM_9604_SBD_TRAFFIC_MANAGEMENT[] = "+SBDLOE";  ///< SBD: Traffic management status
const char IRIDIUM_9604_SBD_READ_DATA[] = "+SBDR";             ///< SBD: Read data (HEX encoded)
const char IRIDIUM_9604_SBD_SESSION_TIMEOUT[] = "+SBDST";      ///< SBD: Session timeout
const char IRIDIUM_9604_SBD_STATUS_EXTENDED[] = "+SBDSX";      ///< SBD: Status extended
const char IRIDIUM_9604_SBD_WRITE_DATA[] = "+SBDW";            ///< SBD: Write data (HEX encoded)
const char IRIDIUM_9604_SBD_REGISTRATION[] = "+SBDREG";        ///< SBD: Query network registration (Additional Commands Beta)
const char IRIDIUM_9604_SAT_RF_SCAN[] = "+RFSCAN";             ///< Satellite RF scan (Additional Commands Beta). Enters a test mode - the module must be rebooted afterwards

// ### URC strings
const char IRIDIUM_9604_READ_SOCKET_URC[] = "+UUSORD:"; ///< The +UUSORD: URC.
const char IRIDIUM_9604_READ_UDP_SOCKET_URC[] = "+UUSORF:"; ///< The +UUSORF: URC.
const char IRIDIUM_9604_LISTEN_SOCKET_URC[] = "+UUSOLI:"; ///< The +UUSOLI: URC.
const char IRIDIUM_9604_CLOSE_SOCKET_URC[] = "+UUSOCL:"; ///< The +UUSOCL: URC.
const char IRIDIUM_9604_GNSS_REQUEST_LOCATION_URC[] = "+UULOC:"; ///< [Not documented for the 9604]
const char IRIDIUM_9604_SIM_STATE_URC[] = "+UUSIMSTAT:"; ///< The +UUSIMSTAT: URC.
const char IRIDIUM_9604_HTTP_COMMAND_URC[] = "+UUHTTPCR:"; ///< The +UUHTTPCR: URC.
const char IRIDIUM_9604_MQTT_COMMAND_URC[] = "+UUMQTTC:"; ///< The +UUMQTTC: URC.
const char IRIDIUM_9604_PING_COMMAND_URC[] = "+UUPING:"; ///< The +UUPING: URC.
const char IRIDIUM_9604_REGISTRATION_STATUS_URC[] = "+CREG:"; ///< The +CREG: URC.
const char IRIDIUM_9604_EPSREGISTRATION_STATUS_URC[] = "+CEREG:"; ///< The +CEREG: URC.
const char IRIDIUM_9604_FTP_COMMAND_URC[] = "+UUFTPCR:"; ///< The +UUFTPCR: URC.
const char IRIDIUM_9604_GNSS_ASSISTED_IND_URC[] = "+UUGIND:";       ///< Assisted GNSS indication URC (enable with AT+UGIND=1): GNSS systems, or the result of an aiding operation
const char IRIDIUM_9604_GNSS_NMEA_URC[] = "+UUGNMEA:";              ///< NMEA message URC (AT+UGNMEA \<output\> 2). New for the 9604
const char IRIDIUM_9604_SAT_INDICATOR_EVENT_URC[] = "+CIEV:";       ///< Satellite indicator event (signal quality, service availability, SV/beam). New for the 9604
const char IRIDIUM_9604_SBD_AUTO_REGISTRATION_URC[] = "+AREG:";     ///< SBD automatic registration event. New for the 9604

// ### Response
const char IRIDIUM_9604_RESPONSE_MORE[] = "\n>"; ///< The "\n>" response.
const char IRIDIUM_9604_RESPONSE_OK[] = "\nOK\r\n"; ///< The "\nOK" response.
const char IRIDIUM_9604_RESPONSE_ERROR[] = "\nERROR\r\n"; ///< The "\nERROR" response.
const char IRIDIUM_9604_RESPONSE_CME_ERROR[] = "\n+CME ERROR:"; ///< The "+CME ERROR: <err>" response (AT+CMEE=1 or 2).
const char IRIDIUM_9604_RESPONSE_CMS_ERROR[] = "\n+CMS ERROR:"; ///< The "+CMS ERROR: <err>" response (SMS commands, AT+CMEE=1 or 2).
const char IRIDIUM_9604_RESPONSE_CONNECT[] = "\r\nCONNECT\r\n"; ///< The "CONNECT" response.
#define IRIDIUM_9604_RESPONSE_OK_OR_ERROR nullptr ///< Wait for either OK or ERROR.

// CTRL+Z and ESC ASCII codes for SMS message sends
const char ASCII_CTRL_Z = 0x1A; ///< Ctrl-Z: ends an SMS message.
const char ASCII_ESC = 0x1B; ///< ESC: cancels an SMS message.
