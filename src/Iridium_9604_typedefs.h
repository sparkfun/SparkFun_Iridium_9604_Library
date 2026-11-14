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
 * @file Iridium_9604_typedefs.h
 *
 * Definitions, enums and structs used by the library API.
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12. The enums have been cross-checked
 * against the Iridium 9604 AT commands manual (9604_AT, v1.5 BETA, 28 Jan 2026): new values are marked
 * "New for the 9604". The satellite (Iridium SBD) definitions are at the end of this file.
 */

#pragma once

#include "sfe_platform.h"

#define IRIDIUM_9604_POWER_PIN -1 ///< Default to no pin
#define IRIDIUM_9604_RESET_PIN -1 ///< The default reset pin: not connected.

// Timing
#define IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT 1000 ///< Timeout (ms).
#define IRIDIUM_9604_10_SEC_TIMEOUT 10000 ///< Timeout (ms).
#define IRIDIUM_9604_55_SECS_TIMEOUT 55000 ///< Timeout (ms).
#define IRIDIUM_9604_2_MIN_TIMEOUT 120000 ///< Timeout (ms).
#define IRIDIUM_9604_3_MIN_TIMEOUT 180000 ///< Timeout (ms).
#define IRIDIUM_9604_SET_BAUD_TIMEOUT 500 ///< Timeout (ms).
#define IRIDIUM_9604_POWER_OFF_PULSE_PERIOD 3200 ///< Hold PWR_ON low for this long to power the module off
#define IRIDIUM_9604_POWER_ON_PULSE_PERIOD 200 ///< Hold PWR_ON low for this long to power the module on. The 9604 needs 0.1 to 0.9 s
#define IRIDIUM_9604_RESET_PULSE_PERIOD 200 ///< Hold RESET_N low for this long to reset / reboot the module (abrupt software reset). The 9604 needs at least 100 ms
#define IRIDIUM_9604_EMERGENCY_SHUTDOWN_PULSE_PERIOD 20000 ///< Hold PWR_ON low for this long to perform an abrupt emergency hardware shutdown. The 9604 needs at least 17 s
#define IRIDIUM_9604_POWER_OFF_TIMEOUT 40000 ///< Datasheet says 40 seconds...
#define IRIDIUM_9604_IP_CONNECT_TIMEOUT 130000 ///< Timeout (ms).
#define IRIDIUM_9604_POLL_DELAY 1 ///< The poll delay (ms).
#define IRIDIUM_9604_SOCKET_WRITE_TIMEOUT 10000 ///< Timeout (ms).
#define IRIDIUM_9604_SECURITY_RESPONSE_TIMEOUT 10000 ///< Timeout (ms).
#define IRIDIUM_9604_SBD_SESSION_DEFAULT_TIMEOUT 300000 ///< Default timeout for an SBD session (+SBDI / +SBDIX / +SBDDET / +SBDREG): 5 minutes
#define IRIDIUM_9604_SBD_CANCEL_TIMEOUT 10000 ///< cancelSBDSession: how long to wait for the module to end the session (final result code) before giving up: 10 seconds
#define IRIDIUM_9604_RESET_TIMEOUT 120000 ///< reset() waits this long for the module to respond after the reset
#define IRIDIUM_9604_SBDLOE_TIMEOUT 15000 ///< +SBDLOE can take up to 10 seconds to acquire the Iridium system time

#define NOT_AT_COMMAND false ///< Do not prefix the command with "AT".
#define AT_COMMAND true ///< Prefix the command with "AT".

// The minimum memory allocation for responses from sendCommandWithResponse
// This needs to be large enough to hold the response you're expecting plus and URC's that may arrive during the timeout
#define minimumResponseAllocation 128 ///< The minimum response buffer size (bytes).

#define IRIDIUM_9604_NUM_SOCKETS 6 ///< The number of sockets.

#define NUM_SUPPORTED_BAUD 8 ///< The number of supported baud rates.
const unsigned long IRIDIUM_9604_SUPPORTED_BAUD[NUM_SUPPORTED_BAUD] = ///< The supported baud rates.
    {
        115200,
        9600,
        19200,
        38400,
        57600,
        230400,
        460800,  // New for the 9604
        921600}; // New for the 9604
#define IRIDIUM_9604_DEFAULT_BAUD_RATE 115200 ///< The default baud rate.

/**
 * @brief Flow control definitions for AT&K
 * Note: SW (XON/XOFF) flow control is not supported on the Iridium 9604.
 * Note: the Iridium 9604 enables hardware flow control (RTS/CTS) by default.
 */
typedef enum
{
  IRIDIUM_9604_DISABLE_FLOW_CONTROL = 0,
  IRIDIUM_9604_ENABLE_FLOW_CONTROL = 3
} IRIDIUM_9604_flow_control_t;

/**
 * @brief The standard Europe profile should be used as the basis for all other MNOs in Europe outside of Vodafone
 * and Deutsche Telekom. However, there may be changes that need to be applied to the module for proper
 * operation with any given European MNO such as attach type, RAT preference, band selection, etc. Please
 * consult with the preferred network provider.
 */
typedef enum
{
  MNO_INVALID = -1,
  MNO_SW_DEFAULT = 0, ///< Undefined / regulatory
  MNO_SIM_ICCID = 1,
  MNO_ATT = 2, ///< AT&T
  MNO_VERIZON = 3,
  MNO_TELSTRA = 4,
  MNO_TMO = 5, ///< T-Mobile US
  MNO_CT = 6,  ///< China Telecom
  MNO_SPRINT = 8,
  MNO_TELEFONICA = 13, ///< New for the 9604
  MNO_VODAFONE = 19,
  MNO_NTT_DOCOMO = 20,
  MNO_TELUS = 21,
  MNO_SOFTBANK = 28,
  MNO_DT = 31, ///< Deutsche Telekom
  MNO_US_CELLULAR = 32,
  MNO_VIVO = 33,         ///< New for the 9604
  MNO_LG_UPLUS = 38,     ///< New for the 9604
  MNO_SKT = 39,
  MNO_KDDI = 41,         ///< New for the 9604
  MNO_ROGERS = 43,       ///< New for the 9604
  MNO_CLARO_BRASIL = 44, ///< New for the 9604
  MNO_TIM_BRASIL = 45,   ///< New for the 9604
  MNO_ORANGE_FRANCE = 46, ///< New for the 9604
  MNO_BELL = 47,         ///< New for the 9604
  MNO_KT = 48,           ///< New for the 9604
  MNO_GLOBAL = 90,
  MNO_STD_EUROPE = 100,
  MNO_STD_EU_NOEPCO = 101,
  MNO_STD_JP = 102,          ///< New for the 9604
  MNO_ATT_2_4_12 = 198,      ///< New for the 9604
  MNO_ATT_GENERIC_VOICE = 199, ///< New for the 9604
  MNO_GCF_PTCRB = 201,       ///< New for the 9604. Conformance testing only
  MNO_FIRSTNET = 206,        ///< New for the 9604
  MNO_VZW_PRIVATE = 207,     ///< New for the 9604
  MNO_VERIZON_GLOBAL = 208   ///< New for the 9604
} mobile_network_operator_t;

/** @brief The library error codes. */
typedef enum
{
  IRIDIUM_9604_ERROR_INVALID = -1,         ///< -1
  IRIDIUM_9604_ERROR_SUCCESS = 0,          ///< 0
  IRIDIUM_9604_ERROR_OUT_OF_MEMORY,        ///< 1
  IRIDIUM_9604_ERROR_TIMEOUT,              ///< 2
  IRIDIUM_9604_ERROR_UNEXPECTED_PARAM,     ///< 3
  IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE,  ///< 4
  IRIDIUM_9604_ERROR_NO_RESPONSE,          ///< 5
  IRIDIUM_9604_ERROR_DEREGISTERED,         ///< 6
  IRIDIUM_9604_ERROR_ZERO_READ_LENGTH,     ///< 7
  IRIDIUM_9604_ERROR_ERROR,                ///< 8
  IRIDIUM_9604_ERROR_SBD_SESSION_FAILED,   ///< 9: New for the 9604. The SBD session (+SBDI / +SBDIX) failed - see getLastSBDSession() and getSBDErrorString()
  IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW,      ///< 10: New for the 9604. The received (MT) SBD message was too large for the buffer and has been truncated
  IRIDIUM_9604_ERROR_SBD_WRITE_FAILED,     ///< 11: New for the 9604. +SBDW returned a non-zero status
  IRIDIUM_9604_ERROR_SBD_BUSY,             ///< 12: New for the 9604. A non-blocking SBD session is in progress: the module cannot accept AT commands until it completes (see setSBDCallback)
  IRIDIUM_9604_ERROR_SBD_CANCELLED         ///< 13: New for the 9604. The non-blocking SBD session was cancelled (see cancelSBDSession)
} IRIDIUM_9604_error_t;
#define IRIDIUM_9604_SUCCESS IRIDIUM_9604_ERROR_SUCCESS ///< Success.

/** @brief The network registration status (+CREG / +CEREG). */
typedef enum
{
  IRIDIUM_9604_REGISTRATION_INVALID = -1,
  IRIDIUM_9604_REGISTRATION_NOT_REGISTERED = 0,
  IRIDIUM_9604_REGISTRATION_HOME = 1,
  IRIDIUM_9604_REGISTRATION_SEARCHING = 2,
  IRIDIUM_9604_REGISTRATION_DENIED = 3,
  IRIDIUM_9604_REGISTRATION_UNKNOWN = 4,
  IRIDIUM_9604_REGISTRATION_ROAMING = 5,
  IRIDIUM_9604_REGISTRATION_HOME_SMS_ONLY = 6,
  IRIDIUM_9604_REGISTRATION_ROAMING_SMS_ONLY = 7,
  IRIDIUM_9604_REGISTRATION_EMERGENCY_SERV_ONLY = 8,
  IRIDIUM_9604_REGISTRATION_HOME_CSFB_NOT_PREFERRED = 9,
  IRIDIUM_9604_REGISTRATION_ROAMING_CSFB_NOT_PREFERRED = 10
} IRIDIUM_9604_registration_status_t;

/** @brief A date. */
struct DateData
{
  uint8_t day; ///< Day.
  uint8_t month; ///< Month.
  unsigned int year; ///< Year.
};

/** @brief A time. */
struct TimeData
{
  uint8_t hour; ///< Hour.
  uint8_t minute; ///< Minute.
  uint8_t second; ///< Second.
  unsigned int ms; ///< Milliseconds.
  uint8_t tzh; ///< Time zone hours.
  uint8_t tzm; ///< Time zone minutes.
};

/** @brief The date and time. */
struct ClockData
{
  struct DateData date; ///< The date.
  struct TimeData time; ///< The time.
};

/** @brief A position. */
struct PositionData
{
  float utc; ///< UTC time.
  float lat; ///< Degrees: +/- 90
  float lon; ///< Degrees: +/- 180
  float alt; ///< Altitude.
  char mode; ///< Mode.
  char status; ///< Status.
};

/** @brief A speed and course. */
struct SpeedData
{
  float speed;  ///< m/s
  float cog;    ///< Degrees
  float magVar; ///< Degrees
};

/** @brief A network operator - from getOperators(). */
struct operator_stats
{
  uint8_t stat; ///< The status: 0 unknown, 1 available, 2 current, 3 forbidden.
  SparkFun_Iridium_9604::sfe_string_t shortOp; ///< The short operator name.
  SparkFun_Iridium_9604::sfe_string_t longOp; ///< The long operator name.
  unsigned long numOp; ///< The numeric operator code.
  uint8_t act; ///< The access technology.
};

/** @brief The extended signal quality (+CESQ). */
typedef struct ext_signal_quality_ {
    unsigned int rxlev; ///< RXLEV.
    unsigned int ber; ///< Bit error rate.
    unsigned int rscp; ///< RSCP.
    unsigned int enc0; ///< Ec/N0.
    unsigned int rsrq; ///< RSRQ.
    unsigned int rsrp; ///< RSRP.
} signal_quality; ///< The extended signal quality (+CESQ).

/** @brief The socket protocols. */
typedef enum
{
  IRIDIUM_9604_TCP = 6,
  IRIDIUM_9604_UDP = 17
} IRIDIUM_9604_socket_protocol_t;

/** @brief The TCP socket status (+USOCTL=socket,10). */
typedef enum
{
  IRIDIUM_9604_TCP_SOCKET_STATUS_INACTIVE,
  IRIDIUM_9604_TCP_SOCKET_STATUS_LISTEN,
  IRIDIUM_9604_TCP_SOCKET_STATUS_SYN_SENT,
  IRIDIUM_9604_TCP_SOCKET_STATUS_SYN_RCVD,
  IRIDIUM_9604_TCP_SOCKET_STATUS_ESTABLISHED,
  IRIDIUM_9604_TCP_SOCKET_STATUS_FIN_WAIT_1,
  IRIDIUM_9604_TCP_SOCKET_STATUS_FIN_WAIT_2,
  IRIDIUM_9604_TCP_SOCKET_STATUS_CLOSE_WAIT,
  IRIDIUM_9604_TCP_SOCKET_STATUS_CLOSING,
  IRIDIUM_9604_TCP_SOCKET_STATUS_LAST_ACK,
  IRIDIUM_9604_TCP_SOCKET_STATUS_TIME_WAIT
} IRIDIUM_9604_tcp_socket_status_t;

/** @brief The SMS message formats (+CMGF). */
typedef enum
{
  IRIDIUM_9604_MESSAGE_FORMAT_PDU = 0,
  IRIDIUM_9604_MESSAGE_FORMAT_TEXT = 1
} IRIDIUM_9604_message_format_t;

/** @brief The +UTIME time modes. */
typedef enum
{
  IRIDIUM_9604_UTIME_MODE_STOP = 0,
  IRIDIUM_9604_UTIME_MODE_PPS,
  IRIDIUM_9604_UTIME_MODE_ONE_SHOT,
  IRIDIUM_9604_UTIME_MODE_EXT_INT
} IRIDIUM_9604_utime_mode_t;

/** @brief The +UTIME time source sensors. */
typedef enum
{
  IRIDIUM_9604_UTIME_SENSOR_NONE = 0,
  IRIDIUM_9604_UTIME_SENSOR_GNSS_LTE = 1,
  IRIDIUM_9604_UTIME_SENSOR_LTE
} IRIDIUM_9604_utime_sensor_t;

/** @brief The +UTIMEIND time indication URC configuration. */
typedef enum
{
  IRIDIUM_9604_UTIME_URC_CONFIGURATION_DISABLED = 0,
  IRIDIUM_9604_UTIME_URC_CONFIGURATION_ENABLED
} IRIDIUM_9604_utime_urc_configuration_t;

/** @brief The SIM states reported by the +UUSIMSTAT URC. */
typedef enum
{
  IRIDIUM_9604_SIM_NOT_PRESENT = 0,
  IRIDIUM_9604_SIM_PIN_NEEDED,
  IRIDIUM_9604_SIM_PIN_BLOCKED,
  IRIDIUM_9604_SIM_PUK_BLOCKED,
  IRIDIUM_9604_SIM_NOT_OPERATIONAL,
  IRIDIUM_9604_SIM_RESTRICTED,
  IRIDIUM_9604_SIM_OPERATIONAL
  //IRIDIUM_9604_SIM_PHONEBOOK_READY, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_USIM_PHONEBOOK_READY, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_TOOLKIT_REFRESH_SUCCESSFUL, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_TOOLKIT_REFRESH_UNSUCCESSFUL, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_PPP_CONNECTION_ACTIVE, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_VOICE_CALL_ACTIVE, // Not reported by Iridium 9604
  //IRIDIUM_9604_SIM_CSD_CALL_ACTIVE // Not reported by Iridium 9604
} IRIDIUM_9604_sim_states_t;

#define IRIDIUM_9604_NUM_PSD_PROFILES 6             ///< Number of supported PSD profiles
#define IRIDIUM_9604_NUM_PDP_CONTEXT_IDENTIFIERS 11 ///< Number of supported PDP context identifiers
#define IRIDIUM_9604_NUM_HTTP_PROFILES 4            ///< Number of supported HTTP profiles

/** @brief The +UHTTP profile parameters. */
typedef enum
{
  IRIDIUM_9604_HTTP_OP_CODE_SERVER_IP = 0,
  IRIDIUM_9604_HTTP_OP_CODE_SERVER_NAME,
  IRIDIUM_9604_HTTP_OP_CODE_USERNAME,
  IRIDIUM_9604_HTTP_OP_CODE_PASSWORD,
  IRIDIUM_9604_HTTP_OP_CODE_AUTHENTICATION,
  IRIDIUM_9604_HTTP_OP_CODE_SERVER_PORT,
  IRIDIUM_9604_HTTP_OP_CODE_SECURE,
  IRIDIUM_9604_HTTP_OP_CODE_REQUEST_TIMEOUT,
  IRIDIUM_9604_HTTP_OP_CODE_ADD_CUSTOM_HEADERS = 9
} IRIDIUM_9604_http_op_codes_t;

/** @brief The +UHTTPC commands. */
typedef enum
{
  IRIDIUM_9604_HTTP_COMMAND_HEAD = 0,
  IRIDIUM_9604_HTTP_COMMAND_GET,
  IRIDIUM_9604_HTTP_COMMAND_DELETE,
  IRIDIUM_9604_HTTP_COMMAND_PUT,
  IRIDIUM_9604_HTTP_COMMAND_POST_FILE,
  IRIDIUM_9604_HTTP_COMMAND_POST_DATA,
  IRIDIUM_9604_HTTP_COMMAND_GET_FOTA = 100
} IRIDIUM_9604_http_commands_t;

/** @brief The HTTP POST content types. */
typedef enum
{
  IRIDIUM_9604_HTTP_CONTENT_APPLICATION_X_WWW = 0,
  IRIDIUM_9604_HTTP_CONTENT_TEXT_PLAIN,
  IRIDIUM_9604_HTTP_CONTENT_APPLICATION_OCTET,
  IRIDIUM_9604_HTTP_CONTENT_MULTIPART_FORM,
  IRIDIUM_9604_HTTP_CONTENT_APPLICATION_JSON,
  IRIDIUM_9604_HTTP_CONTENT_APPLICATION_XML,
  IRIDIUM_9604_HTTP_CONTENT_USER_DEFINED
} IRIDIUM_9604_http_content_types_t;

/** @brief The +UMQTTNV operations. */
typedef enum
{
    IRIDIUM_9604_MQTT_NV_RESTORE = 0,
    IRIDIUM_9604_MQTT_NV_SET,
    IRIDIUM_9604_MQTT_NV_STORE,
} IRIDIUM_9604_mqtt_nv_parameter_t;

/** @brief The +UMQTT profile parameters. */
typedef enum
{
    IRIDIUM_9604_MQTT_PROFILE_CLIENT_ID = 0,
    IRIDIUM_9604_MQTT_PROFILE_SERVERNAME = 2,
    IRIDIUM_9604_MQTT_PROFILE_IPADDRESS,
    IRIDIUM_9604_MQTT_PROFILE_USERNAMEPWD,
    IRIDIUM_9604_MQTT_PROFILE_QOS = 6,
    IRIDIUM_9604_MQTT_PROFILE_RETAIN,
    IRIDIUM_9604_MQTT_PROFILE_TOPIC,
    IRIDIUM_9604_MQTT_PROFILE_MESSAGE,
    IRIDIUM_9604_MQTT_PROFILE_INACTIVITYTIMEOUT,
    IRIDIUM_9604_MQTT_PROFILE_SECURE,
} IRIDIUM_9604_mqtt_profile_opcode_t;

/** @brief The +UMQTTC commands. */
typedef enum
{
  IRIDIUM_9604_MQTT_COMMAND_INVALID = -1,
  IRIDIUM_9604_MQTT_COMMAND_LOGOUT = 0,
  IRIDIUM_9604_MQTT_COMMAND_LOGIN,
  IRIDIUM_9604_MQTT_COMMAND_PUBLISH,
  IRIDIUM_9604_MQTT_COMMAND_PUBLISHFILE,
  IRIDIUM_9604_MQTT_COMMAND_SUBSCRIBE,
  IRIDIUM_9604_MQTT_COMMAND_UNSUBSCRIBE,
  IRIDIUM_9604_MQTT_COMMAND_READ,
  IRIDIUM_9604_MQTT_COMMAND_RCVMSGFORMAT,
  IRIDIUM_9604_MQTT_COMMAND_PING,
  IRIDIUM_9604_MQTT_COMMAND_PUBLISHBINARY,
} IRIDIUM_9604_mqtt_command_opcode_t;

constexpr uint16_t MAX_MQTT_HEX_MSG_LEN = 512; ///< The maximum MQTT HEX message length (bytes).
constexpr uint16_t MAX_MQTT_DIRECT_MSG_LEN = 1024; ///< The maximum MQTT direct message length (bytes).

/** @brief The +UFTP profile parameters. */
typedef enum
{
    IRIDIUM_9604_FTP_PROFILE_IPADDRESS = 0,
    IRIDIUM_9604_FTP_PROFILE_SERVERNAME,
    IRIDIUM_9604_FTP_PROFILE_USERNAME,
    IRIDIUM_9604_FTP_PROFILE_PWD,
    IRIDIUM_9604_FTP_PROFILE_ACCOUNT,
    IRIDIUM_9604_FTP_PROFILE_TIMEOUT,
    IRIDIUM_9604_FTP_PROFILE_MODE
} IRIDIUM_9604_ftp_profile_opcode_t;

/** @brief The +UFTPC commands. */
typedef enum
{
  IRIDIUM_9604_FTP_COMMAND_INVALID = -1,
  IRIDIUM_9604_FTP_COMMAND_LOGOUT = 0,
  IRIDIUM_9604_FTP_COMMAND_LOGIN,
  IRIDIUM_9604_FTP_COMMAND_DELETE_FILE,
  IRIDIUM_9604_FTP_COMMAND_RENAME_FILE,
  IRIDIUM_9604_FTP_COMMAND_GET_FILE,
  IRIDIUM_9604_FTP_COMMAND_PUT_FILE,
  IRIDIUM_9604_FTP_COMMAND_GET_FILE_DIRECT,
  IRIDIUM_9604_FTP_COMMAND_PUT_FILE_DIRECT,
  IRIDIUM_9604_FTP_COMMAND_CHANGE_DIR,
  IRIDIUM_9604_FTP_COMMAND_MKDIR = 10,
  IRIDIUM_9604_FTP_COMMAND_RMDIR,
  IRIDIUM_9604_FTP_COMMAND_DIR_INFO = 13,
  IRIDIUM_9604_FTP_COMMAND_LS,
  IRIDIUM_9604_FTP_COMMAND_GET_FOTA_FILE = 100
} IRIDIUM_9604_ftp_command_opcode_t;

/** @brief The +UPSD packet switched data profile parameters. */
typedef enum
{
  IRIDIUM_9604_PSD_CONFIG_PARAM_PROTOCOL = 0,
  IRIDIUM_9604_PSD_CONFIG_PARAM_APN,
  //IRIDIUM_9604_PSD_CONFIG_PARAM_USERNAME, // Not allowed on Iridium 9604
  //IRIDIUM_9604_PSD_CONFIG_PARAM_PASSWORD, // Not allowed on Iridium 9604
  IRIDIUM_9604_PSD_CONFIG_PARAM_DNS1 = 4,
  IRIDIUM_9604_PSD_CONFIG_PARAM_DNS2,
  //IRIDIUM_9604_PSD_CONFIG_PARAM_AUTHENTICATION, // Not allowed on Iridium 9604
  //IRIDIUM_9604_PSD_CONFIG_PARAM_IP_ADDRESS, // Not allowed on Iridium 9604
  //IRIDIUM_9604_PSD_CONFIG_PARAM_DATA_COMPRESSION, // Not allowed on Iridium 9604
  //IRIDIUM_9604_PSD_CONFIG_PARAM_HEADER_COMPRESSION, // Not allowed on Iridium 9604
  IRIDIUM_9604_PSD_CONFIG_PARAM_MAP_TO_CID = 100
} IRIDIUM_9604_pdp_configuration_parameter_t;

/** @brief The +UPSD protocol types. */
typedef enum
{
  IRIDIUM_9604_PSD_PROTOCOL_IPV4 = 0,
  IRIDIUM_9604_PSD_PROTOCOL_IPV6,
  IRIDIUM_9604_PSD_PROTOCOL_IPV4V6_V4_PREF,
  IRIDIUM_9604_PSD_PROTOCOL_IPV4V6_V6_PREF
} IRIDIUM_9604_pdp_protocol_type_t;

/** @brief The +UPSDA packet switched data profile actions. */
typedef enum
{
  IRIDIUM_9604_PSD_ACTION_RESET = 0,
  IRIDIUM_9604_PSD_ACTION_STORE,
  IRIDIUM_9604_PSD_ACTION_LOAD,
  IRIDIUM_9604_PSD_ACTION_ACTIVATE,
  IRIDIUM_9604_PSD_ACTION_DEACTIVATE
} IRIDIUM_9604_pdp_actions_t;

/** @brief The +USECPRF security profile parameters. */
typedef enum
{
  IRIDIUM_9604_SEC_PROFILE_PARAM_CERT_VAL_LEVEL = 0,
  IRIDIUM_9604_SEC_PROFILE_PARAM_TLS_VER,
  IRIDIUM_9604_SEC_PROFILE_PARAM_CYPHER_SUITE,
  IRIDIUM_9604_SEC_PROFILE_PARAM_ROOT_CA,
  IRIDIUM_9604_SEC_PROFILE_PARAM_HOSTNAME,
  IRIDIUM_9604_SEC_PROFILE_PARAM_CLIENT_CERT,
  IRIDIUM_9604_SEC_PROFILE_PARAM_CLIENT_KEY,
  IRIDIUM_9604_SEC_PROFILE_PARAM_CLIENT_KEY_PWD,
  IRIDIUM_9604_SEC_PROFILE_PARAM_PSK,
  IRIDIUM_9604_SEC_PROFILE_PARAM_PSK_IDENT,
  IRIDIUM_9604_SEC_PROFILE_PARAM_SNI,
} IRIDIUM_9604_sec_profile_parameter_t;

/** @brief The +USECPRF certificate validation levels. */
typedef enum
{
  IRIDIUM_9604_SEC_PROFILE_CERTVAL_OPCODE_NO = 0,
  IRIDIUM_9604_SEC_PROFILE_CERTVAL_OPCODE_YESNOURL,
  IRIDIUM_9604_SEC_PROFILE_CERVTAL_OPCODE_YESURL,
  IRIDIUM_9604_SEC_PROFILE_CERTVAL_OPCODE_YESURLDATE,
} IRIDIUM_9604_sec_profile_certval_op_code_t;

/** @brief The +USECPRF TLS versions. */
typedef enum
{
  IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_ANYVER = 0,
  IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_VER1_0,
  IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_VER1_1,
  IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_VER1_2,
  IRIDIUM_9604_SEC_PROFILE_TLS_OPCODE_VER1_3,
} IRIDIUM_9604_sec_profile_tls_op_code_t;

/** @brief The +USECPRF cipher suites. */
typedef enum
{
  IRIDIUM_9604_SEC_PROFILE_SUITE_OPCODE_PROPOSEDDEFAULT = 0,
} IRIDIUM_9604_sec_profile_suite_op_code_t;

/** @brief The +USECMNG operations. */
typedef enum
{
    IRIDIUM_9604_SEC_MANAGER_OPCODE_IMPORT = 0,
} IRIDIUM_9604_sec_manager_opcode_t;

/** @brief The +USECMNG certificate / key types. */
typedef enum
{
    IRIDIUM_9604_SEC_MANAGER_ROOTCA = 0,
    IRIDIUM_9604_SEC_MANAGER_CLIENT_CERT,
    IRIDIUM_9604_SEC_MANAGER_CLIENT_KEY,
    IRIDIUM_9604_SEC_MANAGER_SERVER_CERT
} IRIDIUM_9604_sec_manager_parameter_t;

/** @brief The module functionality levels (+CFUN). */
typedef enum
{
  MINIMUM_FUNCTIONALITY = 0, ///< (disable both transmit and receive RF circuits by deactivating both CS and PS services)
  FULL_FUNCTIONALITY = 1,
  AIRPLANE_MODE = 4,
  SIM_TOOLKIT_ENABLE_DEDICATED = 6,
  SIM_TOOLKIT_DISABLE_DEDICATED = 7,
  SIM_TOOLKIT_ENABLE_RAW = 9,
  FAST_SAFE_POWER_OFF = 10,
  //SILENT_RESET_WITHOUT_SIM = 15, // Not supported by the SARA-R5. Documented for the 9604, but not in the list of allowed values
  SILENT_RESET_WITH_SIM = 16
  //MINIMUM_FUNCTIONALITY = 19, // Not supported on Iridium 9604
  //DEEP_LOW_POWER_STATE = 127 // Not supported on Iridium 9604
} IRIDIUM_9604_functionality_t;


// ===========================================================================================
// Radio Access Technology (+URAT)
// ===========================================================================================

/** @brief The radio access technologies (+URAT). New for the 9604. */
typedef enum
{
  IRIDIUM_9604_RAT_INVALID = -1,
  IRIDIUM_9604_RAT_LTE_CAT_M1 = 7, ///< Factory-programmed value
  IRIDIUM_9604_RAT_SATELLITE = 10  ///< Iridium SBD
} IRIDIUM_9604_rat_t;

// ===========================================================================================
// GNSS (+UGPS) - these replace the gnss_system_t and gnss_aiding_mode_t enums which were nested
// inside the SARA_R5 class. The old names are still available inside the class as typedefs.
// ===========================================================================================

/** @brief The GNSS systems (+UGPS). Values can be added together. */
typedef enum
{
  GNSS_SYSTEM_GPS = 1,
  GNSS_SYSTEM_SBAS = 2,
  GNSS_SYSTEM_GALILEO = 4,
  GNSS_SYSTEM_BEIDOU = 8, ///< BeiDou B1I
  GNSS_SYSTEM_IMES = 16,
  GNSS_SYSTEM_QZSS = 32,
  GNSS_SYSTEM_GLONASS = 64,
  GNSS_SYSTEM_BEIDOU_B1C = 128, ///< New for the 9604
  GNSS_SYSTEM_QZSS_L1S = 256    ///< New for the 9604
} IRIDIUM_9604_gnss_system_t;

/** @brief The GNSS aiding modes (+UGPS). Values can be added together. */
typedef enum
{
  GNSS_AIDING_MODE_NONE = 0,
  GNSS_AIDING_MODE_AUTOMATIC = 1,
  GNSS_AIDING_MODE_ASSISTNOW_OFFLINE = 2,
  GNSS_AIDING_MODE_ASSISTNOW_ONLINE = 4,
  GNSS_AIDING_MODE_ASSISTNOW_AUTONOMOUS = 8,
  GNSS_AIDING_MODE_POINT_PERFECT = 16 ///< New for the 9604
} IRIDIUM_9604_gnss_aiding_mode_t;

// ===========================================================================================
// GNSS NMEA (+UGNMEA)
// ===========================================================================================

// The NMEA <output> destination bitmask. The values can be combined
const uint8_t IRIDIUM_9604_NMEA_OUTPUT_DISABLED = 0; ///< The module sets \<output\> to 0 when \<rate\> is 0
const uint8_t IRIDIUM_9604_NMEA_OUTPUT_MEMORY = 1;   ///< Save the NMEA string in the module's memory buffer (default). Read it with getNMEA() / AT+UGNMEA?
const uint8_t IRIDIUM_9604_NMEA_OUTPUT_URC = 2;      ///< Output the NMEA string as a +UUGNMEA URC. Process it with bufferedPoll()
const uint8_t IRIDIUM_9604_NMEA_OUTPUT_UART = 4;     ///< Send the NMEA string to the GNSS UART

// The NMEA messages supported by AT+UGNMEA
#define IRIDIUM_9604_NUM_NMEA_MESSAGES 13 ///< The number of NMEA messages supported by AT+UGNMEA.
/** @brief The NMEA messages supported by AT+UGNMEA. */
const char IRIDIUM_9604_NMEA_MESSAGES[IRIDIUM_9604_NUM_NMEA_MESSAGES][4] = {
    "DTM", "GBS", "GGA", "GLL", "GNS", "GRS", "GSA", "GST", "GSV", "RMC", "VLW", "VTG", "ZDA"};

// ===========================================================================================
// Satellite (Iridium SBD) - section 26 of the 9604 AT commands manual
// ===========================================================================================

// Maximum SBD message sizes
#define IRIDIUM_9604_SBD_MAX_MO_LENGTH 340 ///< +SBDW: the mobile originated buffer can hold up to 340 bytes
#define IRIDIUM_9604_SBD_MAX_MT_LENGTH 270 ///< +SBDR: the mobile terminated buffer can hold up to 270 bytes

/**
 * @brief Satellite system information (+USATINFO)
 */
typedef struct
{
  int op;                  ///< \<operator\>: satellite system identifier. 1 = Iridium
  char protocol[8];        ///< \<protocol\>: e.g. "SBD"
  char stackVersion[32];   ///< \<NetworkStackVersion\>: Iridium SBD CP network stack version
} IRIDIUM_9604_sat_info_t;

/**
 * @brief +CIER \<mode\>
 */
typedef enum
{
  IRIDIUM_9604_CIER_MODE_DISABLE = 0, ///< Disable indicator event reporting; buffer the most recent indicator event (default)
  IRIDIUM_9604_CIER_MODE_ENABLE = 1   ///< Enable indicator event reporting (+CIEV URCs)
} IRIDIUM_9604_cier_mode_t;

/**
 * @brief +CIEV indicators
 */
typedef enum
{
  IRIDIUM_9604_CIEV_SIGNAL_QUALITY = 0,       ///< +CIEV:0,\<rssi\> (0-5 bars)
  IRIDIUM_9604_CIEV_SERVICE_AVAILABILITY = 1, ///< +CIEV:1,\<value\> (0 = unavailable, 1 = available)
  IRIDIUM_9604_CIEV_ANTENNA = 2,              ///< Deprecated
  IRIDIUM_9604_CIEV_SV_BEAM_COORDINATES = 3   ///< +CIEV:3,\<sv_id\>,\<beam_id\>,\<sv_bm\>,\<x\>,\<y\>,\<z\>
} IRIDIUM_9604_ciev_indicator_t;

/**
 * @brief The +CIEV:3 SV and beam coordinates
 */
typedef struct
{
  int svId;   ///< ID of the SV, range 1..127
  int beamId; ///< ID of the spot beam received, range 1..48
  int svBm;   ///< 0: the coordinates are of the beam centre landing position; 1: the coordinates are of the SV
  int x;      ///< Grid coordinates in 1km units, range approx. -7160..+7160
  int y; ///< Y coordinate (km).
  int z; ///< Z coordinate (km).
} IRIDIUM_9604_sv_beam_coords_t;

/**
 * @brief +CULK lock status
 */
typedef enum
{
  IRIDIUM_9604_LOCK_STATUS_INVALID = -1,
  IRIDIUM_9604_LOCK_STATUS_UNLOCKED = 0,
  IRIDIUM_9604_LOCK_STATUS_LOCKED = 1,
  IRIDIUM_9604_LOCK_STATUS_PERMANENTLY_LOCKED = 2
} IRIDIUM_9604_lock_status_t;

/**
 * @brief +SBDAREG automatic registration mode
 */
typedef enum
{
  IRIDIUM_9604_SBDAREG_MODE_DISABLED = 0,       ///< Disable automatic registration (default)
  IRIDIUM_9604_SBDAREG_MODE_AUTOMATIC = 1,      ///< "Automatic"
  IRIDIUM_9604_SBDAREG_MODE_ASK = 2,            ///< "Ask"
  IRIDIUM_9604_SBDAREG_MODE_AUTOMATIC_REPORT = 3, ///< "Automatic" + report \<event\>=3
  IRIDIUM_9604_SBDAREG_MODE_ASK_REPORT = 4        ///< "Ask" + report \<event\>=3
} IRIDIUM_9604_sbdareg_mode_t;

/**
 * @brief +AREG \<event\>
 */
typedef enum
{
  IRIDIUM_9604_AREG_EVENT_SUGGEST_REGISTRATION = 0, ///< Suggest FA makes a registration attempt ("Ask" modes)
  IRIDIUM_9604_AREG_EVENT_SUCCESS = 1,              ///< Auto-registration has been performed successfully ("Automatic" modes)
  IRIDIUM_9604_AREG_EVENT_FAILED = 2,               ///< Auto-registration has failed and will be retried after a delay ("Automatic" modes)
  IRIDIUM_9604_AREG_EVENT_NO_CHANGE = 3             ///< Passive Geolocation performed; location has not changed enough to require a new registration (modes 3 and 4)
} IRIDIUM_9604_areg_event_t;

/**
 * @brief +SBDD buffer selection
 */
typedef enum
{
  IRIDIUM_9604_SBD_CLEAR_MO = 0,  ///< Clear the mobile originated buffer
  IRIDIUM_9604_SBD_CLEAR_MT = 1,  ///< Clear the mobile terminated buffer
  IRIDIUM_9604_SBD_CLEAR_BOTH = 2 ///< Clear both buffers
} IRIDIUM_9604_sbd_clear_t;

// +SBDDSC Delivery Short Code flags. Values can be added together. At the time of writing, the network
// supports only 0x00, 0x40 and 0x80
const uint8_t IRIDIUM_9604_SBDDSC_HOLD_MT_DELIVERY = 0x80;    ///< Hold MT message delivery
const uint8_t IRIDIUM_9604_SBDDSC_LEAVE_MT_IN_QUEUE = 0x40;   ///< Leave MT message in queue after delivery
const uint8_t IRIDIUM_9604_SBDDSC_DESTINATION_IN_MO = 0x20;   ///< Destination in MO payload (not yet implemented on the network)

/**
 * @brief The result of an SBD session (+SBDI / +SBDIX)
 */
typedef struct
{
  int moStatus;  ///< \<MO status\>. +SBDIX: 0 to -4 = success; -5 and below = failure (see getSBDErrorString). +SBDI: 0 = no message to send, 1 = success, 2 = error
  int moMSN;     ///< \<MOMSN\>: Mobile Originated Message Sequence Number (0-65535)
  int mtStatus;  ///< \<MT status\>: 0 = no message; 1 = message received; 2 = error
  int mtMSN;     ///< \<MTMSN\>: Mobile Terminated Message Sequence Number. Indeterminate if mtStatus is 0
  int mtLength;  ///< \<MT length\>: length in bytes of the received MT message. 0 if none
  int mtQueued;  ///< \<MT queued\>: count of MT messages waiting at the gateway
} IRIDIUM_9604_sbd_session_t;

/**
 * @brief The PWR_ON / RESET_N pin write callback - see setPowerOnPinWriteCallback() and setResetPinWriteCallback().
 *
 * state is the level the 9604's pin should see: false = pull the pin low (assert it); true = release the pin
 * (it is pulled high by the module's internal pull-up). E.g. on the SparkFun RockBLOCK 9604 Shield, a TCA9555
 * port expander pin drives a FET which pulls the 9604 pin low, so the callback writes !state to the expander pin.
 */
typedef void (*IRIDIUM_9604_pin_write_callback_t)(bool state);

/**
 * @brief The SBD session callback - see setSBDCallback()
 *
 * status: IRIDIUM_9604_SUCCESS; IRIDIUM_9604_ERROR_SBD_SESSION_FAILED (see session->moStatus and getSBDErrorString());
 * IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW; IRIDIUM_9604_ERROR_ERROR (the module returned ERROR / +CME ERROR - see getLastErrorText());
 * IRIDIUM_9604_ERROR_TIMEOUT; IRIDIUM_9604_ERROR_SBD_CANCELLED.
 * session: the +SBDIX / +SBDI result. nullptr if no result was received (ERROR, timeout, or cancelled before the result arrived).
 * Only valid during the callback: copy it to keep it (or call getLastSBDSession()).
 */
typedef void (*IRIDIUM_9604_sbd_callback_t)(IRIDIUM_9604_error_t status, const IRIDIUM_9604_sbd_session_t *session);

/**
 * @brief The result of +SBDSX
 */
typedef struct
{
  int moFlag;     ///< \<MO flag\>: 0 = no message in MO buffer; 1 = message in MO buffer
  int moMSN;      ///< \<MOMSN\>: the sequence number that will be used during the next MO SBD session
  int mtFlag;     ///< \<MT flag\>: 0 = no message in MT buffer; 1 = message in MT buffer
  int mtMSN;      ///< \<MTMSN\>: the sequence number used in the most recent MT SBD session. -1 if nothing in the MT buffer
  int raFlag;     ///< \<RA flag\>: 1 = an SBD ring alert has been received and needs to be answered
  int msgWaiting; ///< \<msg waiting\>: how many MT messages are queued at the gateway
} IRIDIUM_9604_sbd_status_t;

/**
 * @brief +SBDREG registration status (Additional Commands Beta)
 */
typedef enum
{
  IRIDIUM_9604_SBDREG_INVALID = -1,
  IRIDIUM_9604_SBDREG_DETACHED = 0,       ///< Detached as a result of a successful +SBDDET or +SBDI
  IRIDIUM_9604_SBDREG_NOT_REGISTERED = 1, ///< Attached but has not provided a good location since it was last detached
  IRIDIUM_9604_SBDREG_REGISTERED = 2,     ///< Attached with a good location
  IRIDIUM_9604_SBDREG_DENIED = 3          ///< The Gateway is denying service
} IRIDIUM_9604_sbdreg_status_t;

// +RFSCAN: 252 RSSI measurements (1/10th dBm), channels 1 to 252
#define IRIDIUM_9604_RFSCAN_NUM_CHANNELS 252 ///< The number of +RFSCAN channels.

// SBD error result codes (Gateway-reported and ISU-reported). The 9604 reports these as negative
// numbers in +SBDIX <MO status> and +SBDDET <error>, and as positive numbers in +AREG <reg error>.
// Use getSBDErrorString() to convert to text.
