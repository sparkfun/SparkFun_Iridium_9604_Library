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
 * @file Iridium_9604.h
 *
 * DevIridium9604: the device class for the Iridium 9604 Hybrid LTE-M Cellular + Iridium Satellite + GNSS
 * module. The user-facing class is SFE_IRIDIUM_9604 - see SparkFun_Iridium_9604.h.
 *
 * Based on the SparkFun u-blox SARA-R5 Arduino Library v1.1.12 - by Paul Clark, October 19th 2020.
 * Based extensively on the Arduino Library for the SparkFun LTE CAT M1/NB-IoT Shield - SARA-R4,
 * written by Jim Lindblom @ SparkFun Electronics, September 5, 2018.
 *
 * Restructured following the SparkFun u-blox GNSS v4 library: the UART is accessed through the
 * IridiumDeviceBus (sfe_bus.h) so the library builds both as an Arduino Library and as an ESP-IDF
 * Component; the diagnostics use SfeDebugPrint (sfe_debug.h); the URCs are processed by self-registering
 * URC handler classes (urcHandler.h); the GNSS NMEA URCs are processed by the self-registering NMEA
 * message classes (nmeaMessage.h).
 *
 * The implementation is split by topic:
 *   Iridium_9604.cpp             core: begin, debug, AT command engine, polling, URCs, power control
 *   Iridium_9604_General.cpp     identification, clock, CellTime, GPIO, functionality, MNO, RAT, baud
 *   Iridium_9604_Network.cpp     LTE-M network service: signal, registration, operators, APN, SIM, PDP
 *   Iridium_9604_SMS.cpp         LTE-M SMS
 *   Iridium_9604_Sockets.cpp     LTE-M TCP / UDP sockets
 *   Iridium_9604_Internet.cpp    LTE-M ping, HTTP, MQTT, FTP, security profiles
 *   Iridium_9604_GNSS.cpp        GNSS power, NMEA (+UGNMEA, +UUGNMEA), position requests, aiding
 *   Iridium_9604_FileSystem.cpp  file system
 *   Iridium_9604_Satellite.cpp   Iridium satellite (SBD)
 */

#pragma once

#include "sfe_platform.h"
#include "sfe_bus.h"
#include "sfe_debug.h"
#include "sfe_ip_address.h"
#include "Iridium_9604_AT_commands.h"
#include "Iridium_9604_typedefs.h"
#include "nmeaMessageVector.h"
#include "urcHandlerVector.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#if defined(SFE_IRIDIUM_ARDUINO)
#define IRIDIUM_9604_DEVICE_BASE_CLASSES public Print, public SparkFun_Iridium_9604::SfeDebugPrint, public SparkFun_Iridium_9604::urcHandlerInterface
#else
#define IRIDIUM_9604_DEVICE_BASE_CLASSES public SparkFun_Iridium_9604::SfeDebugPrint, public SparkFun_Iridium_9604::urcHandlerInterface ///< The base classes of DevIridium9604. On Arduino, DevIridium9604 is also a Print.
#endif

/** @brief The Iridium 9604 device class: all of the AT command, URC, NMEA and satellite methods. Use SFE_IRIDIUM_9604, which adds the begin() methods. */
class DevIridium9604 : IRIDIUM_9604_DEVICE_BASE_CLASSES
{
public:
  // The library's portable types. On Arduino: sfe_string_t is String; sfe_ip_address_t is IPAddress;
  // sfe_print_t is Print. On ESP-IDF: std::string; SparkFun_Iridium_9604::SfeIPAddress; SparkFun_Iridium_9604::SfeOutput.
  typedef SparkFun_Iridium_9604::sfe_string_t sfe_string_t; ///< The string type: String on Arduino; std::string on ESP-IDF.
  typedef SparkFun_Iridium_9604::sfe_ip_address_t sfe_ip_address_t; ///< The IP address type: IPAddress on Arduino; SfeIPAddress on ESP-IDF.
  typedef SparkFun_Iridium_9604::sfe_print_t sfe_print_t; ///< The print type: Print on Arduino; SfeOutput on ESP-IDF.
  typedef SparkFun_Iridium_9604::nmeaMessage nmeaMessage; ///< The NMEA message class (SparkFun_Iridium_9604::nmeaMessage).
  typedef SparkFun_Iridium_9604::nmeaCallbackDataCommon_t nmeaCallbackDataCommon_t; ///< The NMEA callback data type (SparkFun_Iridium_9604::nmeaCallbackDataCommon_t).
  typedef SparkFun_Iridium_9604::urcCallback_t urcCallback_t; ///< The generic URC callback type. Cast your callback to this for setURCCallback().

  // Constructor
  // The library will use the powerPin and resetPin (if provided) to power the module off/on and perform an emergency reset
  // maxInitTries sets the maximum number of initialization attempts. init is called by begin.
  /**
   * @brief Construct a DevIridium9604 object. Use SFE_IRIDIUM_9604 (SparkFun_Iridium_9604.h), which adds the begin() methods.
   *
   * The library uses powerPin and resetPin (if provided) to power the module off / on and to perform an emergency reset.
   *
   * @param powerPin The GPIO connected to the module's PWR_ON pin, or -1 if not connected.
   * @param resetPin The GPIO connected to the module's RESET_N pin, or -1 if not connected.
   * @param maxInitTries The maximum number of initialization attempts made by begin().
   */
  DevIridium9604(int powerPin = IRIDIUM_9604_POWER_PIN, int resetPin = IRIDIUM_9604_RESET_PIN, uint8_t maxInitTries = 9);

  /**
   * @brief Destroy the DevIridium9604 object, freeing the backlog and receive buffers.
   */
  ~DevIridium9604();

  // Communication bus. Called by the begin() methods of SFE_IRIDIUM_9604 (see SparkFun_Iridium_9604.h)
  /**
   * @brief Set the communication bus. Called by the begin() methods of SFE_IRIDIUM_9604. Call it yourself to use your own IridiumDeviceBus.
   *
   * @param theBus The bus object to use - e.g. an SfeSerial.
   */
  void setCommunicationBus(SparkFun_Iridium_9604::IridiumDeviceBus &theBus);
  // Initialize the module and ensure it's connected. Called by the begin() methods of SFE_IRIDIUM_9604
  /**
   * @brief Initialize the module and ensure it is connected. Autobauds the module to baud if required. Called by the begin() methods of SFE_IRIDIUM_9604 - after setCommunicationBus.
   *
   * @param baud The baud rate. The library autobauds the module to this rate if required.
   * @return true if the module responded and was initialized.
   */
  bool begin(unsigned long baud);

  // Debug prints
#if defined(SFE_IRIDIUM_ARDUINO)
  /**
   * @brief Turn on the debug messages.
   *
   * @param debugPort Where to print the messages. Defaults to Serial (Arduino) or stdout (ESP-IDF).
   */
  void enableDebugging(sfe_print_t &debugPort = Serial);   // Turn on debug printing. If user doesn't specify then Serial will be used.
  /**
   * @brief Turn on the AT command debug messages: every AT command and response is printed.
   *
   * @param debugPort Where to print the messages. Defaults to Serial (Arduino) or stdout (ESP-IDF).
   */
  void enableAtDebugging(sfe_print_t &debugPort = Serial); // Turn on AT debug printing. If user doesn't specify then Serial will be used.
#else
  /**
   * @brief Turn on the debug messages.
   *
   * @param debugPort Where to print the messages. Defaults to Serial (Arduino) or stdout (ESP-IDF).
   */
  void enableDebugging(sfe_print_t &debugPort = SparkFun_Iridium_9604::sfeStdout);   // Turn on debug printing. If user doesn't specify then stdout will be used.
  /**
   * @brief Turn on the AT command debug messages: every AT command and response is printed.
   *
   * @param debugPort Where to print the messages. Defaults to Serial (Arduino) or stdout (ESP-IDF).
   */
  void enableAtDebugging(sfe_print_t &debugPort = SparkFun_Iridium_9604::sfeStdout); // Turn on AT debug printing. If user doesn't specify then stdout will be used.
#endif
  /**
   * @brief Turn off the debug messages.
   */
  void disableDebugging(void);   // Turn off debug printing
  /**
   * @brief Turn off the AT command debug messages.
   */
  void disableAtDebugging(void); // Turn off AT debug printing

  // Invert the polarity of the power pin - if required
  // Normally the module's power pin is pulled low and released to toggle the power
  // But the Asset Tracker needs this to be pulled high and released instead
  /**
   * @brief Invert the polarity of the power pin, if required. Normally the module's PWR_ON pin is pulled low and released to toggle the power. Some boards need it to be pulled high and released instead.
   *
   * Ignored if a PWR_ON pin write callback has been set (see setPowerOnPinWriteCallback).
   *
   * @param invert true to invert the power pin polarity.
   */
  void invertPowerPin(bool invert = false);

  /**
   * @brief Set a callback to write the 9604 PWR_ON pin - in place of the GPIO pin passed to the constructor.
   *
   * Use this if PWR_ON is not driven by a GPIO pin. E.g. on the SparkFun RockBLOCK 9604 Shield, PWR_ON is
   * driven through a TCA9555 I2C port expander: driving the expander pin high pulls PWR_ON low (through a FET
   * on the RockBLOCK). powerOn, powerOff, modulePowerOn and hwEmergencyShutdown call the callback. The powerPin
   * passed to the constructor can be -1. invertPowerPin is ignored.
   *
   * @param callback The callback: void callback(bool state). state is the level the PWR_ON pin should see:
   *        false = pull PWR_ON low (asserted); true = release PWR_ON (high, via the module's internal pull-up).
   *        nullptr to use the GPIO pin again.
   */
  void setPowerOnPinWriteCallback(IRIDIUM_9604_pin_write_callback_t callback) { _powerOnPinWriteCallback = callback; }
  /**
   * @brief Set a callback to write the 9604 RESET_N pin - in place of the GPIO pin passed to the constructor.
   *
   * Use this if RESET_N is not driven by a GPIO pin. E.g. on the SparkFun RockBLOCK 9604 Shield, RESET_N is
   * driven through a TCA9555 I2C port expander: driving the expander pin high pulls RESET_N low (through a FET on
   * the Shield and the TPS3808 supervisor on the RockBLOCK). hwReset calls the callback. The resetPin passed to the
   * constructor can be -1.
   *
   * @param callback The callback: void callback(bool state). state is the level the RESET_N pin should see:
   *        false = pull RESET_N low (asserted); true = release RESET_N (high, via the module's internal pull-up).
   *        nullptr to use the GPIO pin again.
   */
  void setResetPinWriteCallback(IRIDIUM_9604_pin_write_callback_t callback) { _resetPinWriteCallback = callback; }
  /**
   * @brief Reset (reboot) the module: hold RESET_N low for IRIDIUM_9604_RESET_PULSE_PERIOD (200 ms), then release it.
   *
   * An abrupt software reset: the current parameter settings are not saved in NVM and there is no network detach.
   * Needs the reset pin (constructor) or a RESET_N pin write callback (setResetPinWriteCallback).
   * The module takes a few seconds to restart: call begin() again afterwards.
   */
  void hwReset(void);
  /**
   * @brief Abrupt emergency hardware shutdown: hold PWR_ON low for IRIDIUM_9604_EMERGENCY_SHUTDOWN_PULSE_PERIOD (20 s), then release it.
   *
   * Blocks for 20 seconds. Use modulePowerOff() (+CPWROFF) - or hwReset() - in preference to this.
   * Needs the power pin (constructor) or a PWR_ON pin write callback (setPowerOnPinWriteCallback).
   */
  void hwEmergencyShutdown(void);

  /**
   * @brief Gracefully disconnect from the network and power the module off (AT+CPWROFF).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t modulePowerOff(void); // Graceful disconnect and shutdown using +CPWROFF.
  /**
   * @brief Power the module on by pulsing the PWR_ON pin. Requires the powerPin to have been provided to the constructor - or a PWR_ON pin write callback (setPowerOnPinWriteCallback).
   */
  void modulePowerOn(void);                  // Requires access to the PWR_ON pin

  // Loop polling and polling setup - process URC's etc. from the module

  // This function was originally written by Matthew Menze for the LTE Shield (SARA-R4) library
  // See: https://github.com/sparkfun/SparkFun_LTE_Shield_Arduino_Library/pull/8
  // It does the same job as ::poll but also processes any 'old' data stored in the backlog first
  // It also has a built-in timeout - which ::poll does not
  // Use this - it is way better than ::poll. Thank you Matthew!
  // bufferedPoll also calls checkCallbacks - to call any NMEA callbacks which are waiting
  /**
   * @brief Process any data from the module: the backlog first, then any fresh serial data. URCs are passed to the registered URC handlers.
   *
   * Call this regularly. It does the same job as poll() but processes any 'old' data stored in the backlog first, and it has a timeout. It also calls checkCallbacks() - to call any NMEA callbacks which are waiting.
   *
   * Originally written by Matthew Menze for the LTE Shield (SARA-R4) library.
   *
   * @return true if any data was processed.
   */
  bool bufferedPoll(void);

  // This is the original poll function.
  // It is 'blocking' - it does not return when serial data is available until it receives a `\n`.
  // ::bufferedPoll is the new improved version. It processes any data in the backlog and includes a timeout.
  // Retained for backward-compatibility and just in case you do want to (temporarily) ignore any data in the backlog
  /**
   * @brief The original poll function. Process one line of serial data from the module. It is 'blocking': it does not return until it receives a \\n. bufferedPoll() is preferred.
   *
   * @return true if any data was processed.
   */
  bool poll(void);

  // Check if any (NMEA) callbacks are waiting to be processed. Called automatically by bufferedPoll
  /**
   * @brief Call any NMEA callbacks which are waiting. Called automatically by bufferedPoll().
   */
  void checkCallbacks(void);

  // Callbacks (called during polling)
  // Generic URC callback registration: urcPrefix is the URC prefix, including the colon, e.g. IRIDIUM_9604_CLOSE_SOCKET_URC ("+UUSOCL:")
  // index selects which of the URC's callbacks to set (usually 0). See urcHandler.h and the urcHandlers folder for the callback signatures.
  // Returns false if no handler is registered for urcPrefix.
  /**
   * @brief Register (or clear) a callback for a URC - generically. The typed helpers (setSocketReadCallback() etc.) call this.
   *
   * See urcHandler.h and the urcHandlers folder for each URC's callback signature(s).
   *
   * @param urcPrefix The URC prefix, including the colon, e.g. IRIDIUM_9604_CLOSE_SOCKET_URC ("+UUSOCL:").
   * @param callback The callback, cast to urcCallback_t. nullptr clears the callback.
   * @param index Which of the URC's callbacks to set. Usually 0.
   * @return true on success; false if no handler is registered for urcPrefix or index is out of range.
   */
  bool setURCCallback(const char *urcPrefix, urcCallback_t callback, uint8_t index = 0);

  /**
   * @brief Set the callback for the socket listen URC (+UUSOLI). Called when a remote client connects to a listening socket.
   *
   * @param socketListenCallback The callback: listening socket, local IP address, listening port, socket, remote IP address, remote port.
   */
  void setSocketListenCallback(void (*socketListenCallback)(int, sfe_ip_address_t, unsigned int, int, sfe_ip_address_t, unsigned int)); // listen Socket, local IP Address, listen Port, socket, remote IP Address, port
  // This is the original read socket callback - called when a +UUSORD or +UUSORF URC is received
  // It works - and handles binary data correctly - but the remote IP Address and Port are lost for UDP connections
  // setSocketReadCallbackPlus is preferred!
  /**
   * @brief Set the original socket read callback - called when a +UUSORD or +UUSORF URC is received. The library reads the data and passes it to the callback.
   *
   * This handles binary data correctly, but the remote IP Address and Port are lost for UDP connections. setSocketReadCallbackPlus() is preferred.
   *
   * @param socketReadCallback The callback: socket, data.
   */
  void setSocketReadCallback(void (*socketReadCallback)(int, sfe_string_t));                                     // socket, read data
  /**
   * @brief Set the socket read callback - called when a +UUSORD or +UUSORF URC is received. The library reads the data and passes it - with its length, the remote IP Address and the remote port - to the callback.
   *
   * @param socketReadCallbackPlus The callback: socket, data, data length, remote IP address, remote port.
   */
  void setSocketReadCallbackPlus(void (*socketReadCallbackPlus)(int, const char *, int, sfe_ip_address_t, int)); // socket, read data, length, remoteAddress, remotePort
  /**
   * @brief Set the callback for the socket close URC (+UUSOCL).
   *
   * @param socketCloseCallback The callback: socket.
   */
  void setSocketCloseCallback(void (*socketCloseCallback)(int));                                                 // socket
  /**
   * @brief Set the callback for the +UULOC location URC (see gpsRequest()).
   *
   * @note This command is not documented in the Iridium 9604 AT commands manual. It is retained from the SARA-R5 library.
   *
   * @param gpsRequestCallback The callback: time, position, speed, uncertainty.
   */
  void setGpsReadCallback(void (*gpsRequestCallback)(ClockData time,
                                                     PositionData gps, SpeedData spd, unsigned long uncertainty));
  /**
   * @brief Set the callback for the SIM state URC (+UUSIMSTAT). See setSIMstateReportingMode().
   *
   * @param simStateRequestCallback The callback: the SIM state.
   */
  void setSIMstateReportCallback(void (*simStateRequestCallback)(IRIDIUM_9604_sim_states_t state));
  /**
   * @brief Set the callback for the assisted GNSS indication URC (+UUGIND). Enable the URC with setGNSSAidingIndication(true).
   *
   * @param gnssAidingCallback The callback: aidMode, result. aidMode 0: result is the activated GNSS systems
   * (IRIDIUM_9604_gnss_system_t values added together). Otherwise aidMode is the aiding mode (1 = local aiding,
   * 2 = AssistNow Offline, 4 = AssistNow Online, 8 = AssistNow Autonomous) and result is the result of the aiding
   * operation: 0 = no error. (1 = wrong URL; 2 = HTTP error; 3 to 7 = socket / connection / DNS errors; 8 = file
   * system error; 9 = generic error; 10 = no answer from GNSS; 16 = authentication token missing. See the 9604 AT
   * commands manual, +UGIND.)
   */
  void setGNSSAidingCallback(void (*gnssAidingCallback)(int aidMode, int result));
  /**
   * @brief Set the callback for the ping result URC (+UUPING). See ping().
   *
   * @param pingRequestCallback The callback: retry number, ping size, remote host name, remote IP address, time to live, round trip time (ms).
   */
  void setPingCallback(void (*pingRequestCallback)(int retry, int p_size, sfe_string_t remote_hostname, sfe_ip_address_t ip, int ttl, long rtt));
  /**
   * @brief Set the callback for the HTTP command result URC (+UUHTTPCR).
   *
   * @param httpCommandRequestCallback The callback: profile, command, result (1 = success).
   */
  void setHTTPCommandCallback(void (*httpCommandRequestCallback)(int profile, int command, int result));
  /**
   * @brief Set the callback for the MQTT command result URC (+UUMQTTC).
   *
   * @param mqttCommandRequestCallback The callback: command, result (1 = success).
   */
  void setMQTTCommandCallback(void (*mqttCommandRequestCallback)(int command, int result));
  /**
   * @brief Set the callback for the FTP command result URC (+UUFTPCR).
   *
   * @param ftpCommandRequestCallback The callback: command, result (1 = success).
   */
  void setFTPCommandCallback(void (*ftpCommandRequestCallback)(int command, int result));

  /**
   * @brief Set the callback for the network registration status URC (+CREG) and enable the URC (AT+CREG=2).
   *
   * @param registrationCallback The callback: status, location area code, cell ID, access technology.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setRegistrationCallback(void (*registrationCallback)(IRIDIUM_9604_registration_status_t status,
                                                                            unsigned int lac, unsigned int ci, int Act));
  /**
   * @brief Set the callback for the EPS network registration status URC (+CEREG) and enable the URC (AT+CEREG=2).
   *
   * @param epsRegistrationCallback The callback: status, tracking area code, cell ID, access technology.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setEpsRegistrationCallback(void (*epsRegistrationCallback)(IRIDIUM_9604_registration_status_t status,
                                                                                  unsigned int tac, unsigned int ci, int Act));

  // Direct write/print to the module serial port
  // On Arduino, DevIridium9604 is a Print - so you can also use print() and println()
  /**
   * @brief Write one byte directly to the module serial port.
   *
   * @param c The byte to write.
   * @return The number of bytes written.
   */
  virtual size_t write(uint8_t c);
  /**
   * @brief Write a NULL-terminated string directly to the module serial port.
   *
   * @param str The NULL-terminated string to write.
   * @return The number of bytes written.
   */
  virtual size_t write(const char *str);
  /**
   * @brief Write a buffer directly to the module serial port.
   *
   * @param buffer The data to write.
   * @param size The number of bytes to write.
   * @return The number of bytes written.
   */
  virtual size_t write(const char *buffer, size_t size);
#if defined(SFE_IRIDIUM_ARDUINO)
  using Print::write;
#endif

  // General AT Commands
  /**
   * @brief Send "AT" and check for "OK".
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t at(void);
  /**
   * @brief Enable or disable the command echo (ATE1 / ATE0). The library disables echo during begin().
   *
   * @param enable true to enable, false to disable.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t enableEcho(bool enable = true);
  /**
   * @brief Configure how the module reports errors (AT+CMEE).
   *
   * begin() selects verbose error reporting (AT+CMEE=2), so a failed command returns (e.g.) "+CME ERROR: Wrong RAT"
   * instead of "ERROR". The library treats "+CME ERROR: <err>" and "+CMS ERROR: <err>" as errors and saves the
   * reason: see getLastErrorText().
   *
   * @param mode 0: plain ERROR; 1: +CME ERROR: \<numeric error code\>; 2: +CME ERROR: \<verbose error text\>.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setErrorReporting(uint8_t mode = 2);
  /**
   * @brief Get the reason for the most recent error.
   *
   * The \<err\> text from the most recent "+CME ERROR: \<err\>" or "+CMS ERROR: \<err\>" response, e.g. "Wrong RAT"
   * or "operation not supported" (or a number, if AT+CMEE=1). Cleared when the next command is sent.
   * Empty if the most recent command succeeded, or failed with a plain ERROR.
   *
   * @return The error text.
   */
  const char *getLastErrorText(void) { return _lastErrorText; }
  /**
   * @brief Read the manufacturer identification (AT+CGMI).
   *
   * @return The manufacturer ID. Empty on failure.
   */
  sfe_string_t getManufacturerID(void);
  /**
   * @brief Read the model identification (AT+CGMM).
   *
   * @return The model ID. Empty on failure.
   */
  sfe_string_t getModelID(void);
  /**
   * @brief Read the firmware version (AT+CGMR).
   *
   * @return The firmware version. Empty on failure.
   */
  sfe_string_t getFirmwareVersion(void);
  /**
   * @brief Read the product serial number (AT+CGSN).
   *
   * @return The serial number. Empty on failure.
   */
  sfe_string_t getSerialNo(void);
  /**
   * @brief Read the cellular IMEI (AT+GSN). See getSatelliteIMEI() for the satellite (SBD) IMEI.
   *
   * @return The IMEI. Empty on failure.
   */
  sfe_string_t getIMEI(void); // The cellular IMEI. See getSatelliteIMEI for the satellite IMEI
  /**
   * @brief Read the SIM International Mobile Subscriber Identity (AT+CIMI).
   *
   * @return The IMSI. Empty on failure.
   */
  sfe_string_t getIMSI(void);
  /**
   * @brief Read the SIM card identification (AT+CCID).
   *
   * @return The CCID. Empty on failure.
   */
  sfe_string_t getCCID(void);
  /**
   * @brief Read the subscriber number (AT+CNUM).
   *
   * @return The subscriber number. Empty on failure.
   */
  sfe_string_t getSubscriberNo(void);
  /**
   * @brief Read the module's capabilities list (AT+GCAP).
   *
   * @return The capabilities. Empty on failure.
   */
  sfe_string_t getCapabilities(void);

  // Control and status AT commands
  /**
   * @brief Reset the module (AT+CFUN=16) and wait for it to restart. Bounded by IRIDIUM_9604_RESET_TIMEOUT.
   *
   * The module is set to minimum functionality (AT+CFUN=0) first: in the satellite RAT, the 9604 refuses AT+CFUN=16
   * ("+CME ERROR: operation not supported") unless it is in minimum functionality. init() is called after the reset.
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t reset(void);
  /**
   * @brief Read the module's real time clock (AT+CCLK?).
   *
   * @return The time: "yy/MM/dd,hh:mm:ss+TZ". Empty on failure.
   */
  sfe_string_t clock(void);
  // TODO: Return a clock struct
  /**
   * @brief Read the module's real time clock (AT+CCLK?) as separate values.
   *
   * @param y Returns the year (two digits: years since 2000).
   * @param mo Returns the month.
   * @param d Returns the day.
   * @param h Returns the hour.
   * @param min Returns the minute.
   * @param s Returns the second.
   * @param tz Returns the time zone, in quarters of an hour.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t clock(uint8_t *y, uint8_t *mo, uint8_t *d,
                             uint8_t *h, uint8_t *min, uint8_t *s, int8_t *tz); // TZ can be +/- and is in increments of 15 minutes. -28 == 7 hours behind UTC/GMT
  /**
   * @brief Set the module's real time clock (AT+CCLK).
   *
   * @param theTime The time: "yy/MM/dd,hh:mm:ss+TZ".
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setClock(sfe_string_t theTime);
  /**
   * @brief Set the module's real time clock (AT+CCLK) from separate values.
   *
   * @param y The year (two digits: years since 2000).
   * @param mo The month (1-12).
   * @param d The day of the month (1-31).
   * @param h The hour (0-23).
   * @param min The minute (0-59).
   * @param s The second (0-59).
   * @param tz The time zone, in quarters of an hour. E.g. -28 is 7 hours behind UTC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setClock(uint8_t y, uint8_t mo, uint8_t d,
                                uint8_t h, uint8_t min, uint8_t s, int8_t tz); // TZ can be +/- and is in increments of 15 minutes. -28 == 7 hours behind UTC/GMT
  /**
   * @brief Enable or disable the automatic time zone update during begin(). Call this before begin(). Default: enabled.
   *
   * @param enable true to enable, false to disable.
   */
  void autoTimeZoneForBegin(bool enable = true);                                // Call autoTimeZoneForBegin(false) _before_ .begin if you want to disable the automatic time zone
  /**
   * @brief Enable or disable the automatic time zone update from the network (AT+CTZU).
   *
   * @param enable true to enable, false to disable.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t autoTimeZone(bool enable);                                // Enable/disable automatic time zone adjustment
  /**
   * @brief Set the time mode and time source (AT+UTIME).
   *
   * @param mode The mode.
   * @param sensor The time source sensor.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setUtimeMode(IRIDIUM_9604_utime_mode_t mode = IRIDIUM_9604_UTIME_MODE_PPS, IRIDIUM_9604_utime_sensor_t sensor = IRIDIUM_9604_UTIME_SENSOR_GNSS_LTE); // Time mode, source etc. (+UTIME)
  /**
   * @brief Read the time mode and time source (AT+UTIME?).
   *
   * @param mode Returns the mode.
   * @param sensor Returns the sensor.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getUtimeMode(IRIDIUM_9604_utime_mode_t *mode, IRIDIUM_9604_utime_sensor_t *sensor);
  /**
   * @brief Configure the +UUTIME time indication URC (AT+UTIMEIND).
   *
   * @param config The URC configuration.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setUtimeIndication(IRIDIUM_9604_utime_urc_configuration_t config = IRIDIUM_9604_UTIME_URC_CONFIGURATION_ENABLED); // +UTIMEIND
  /**
   * @brief Read the time indication URC configuration (AT+UTIMEIND?).
   *
   * @param config Returns the configuration.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getUtimeIndication(IRIDIUM_9604_utime_urc_configuration_t *config);
  /**
   * @brief Set the time offsets (AT+UTIMECFG).
   *
   * @param offsetNanoseconds The offset in nanoseconds.
   * @param offsetSeconds The offset in seconds.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setUtimeConfiguration(int32_t offsetNanoseconds = 0, int32_t offsetSeconds = 0); // +UTIMECFG
  /**
   * @brief Read the time offsets (AT+UTIMECFG?).
   *
   * @param offsetNanoseconds Returns the offset in nanoseconds.
   * @param offsetSeconds Returns the offset in seconds.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getUtimeConfiguration(int32_t *offsetNanoseconds, int32_t *offsetSeconds);

  // Network service AT commands
  /**
   * @brief Read the received signal strength (AT+CSQ). Cellular (LTE-M) only.
   *
   * For the satellite signal quality, see setIndicatorEventReporting() and getSatelliteSignalQuality().
   *
   * @return The RSSI (0-31, or 99 if unknown), or -1 on failure.
   */
  int8_t rssi(void); // Receive signal strength (+CSQ). Cellular (LTE-M) only. For the satellite signal quality, see setIndicatorEventReporting
  /**
   * @brief Read the extended signal quality (AT+CESQ). Cellular (LTE-M) only.
   *
   * @param signal_quality Returns the extended signal quality.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getExtSignalQuality(signal_quality &signal_quality);

  /**
   * @brief Read the network registration status (AT+CEREG? or AT+CREG?).
   *
   * @param eps true to read the EPS registration status (+CEREG); false to read +CREG.
   * @return The registration status. IRIDIUM_9604_REGISTRATION_INVALID on failure.
   */
  IRIDIUM_9604_registration_status_t registration(bool eps = true);
  /**
   * @brief Set the Mobile Network Operator (MNO) profile (AT+UMNOPROF). Checks the current profile first and only changes it if required.
   *
   * @param mno The Mobile Network Operator profile, e.g. MNO_GLOBAL.
   * @param autoReset true to reset the module after changing the profile.
   * @param urcNotification true to enable the +UMNOPROF URC.
   * @return true on success.
   */
  bool setNetworkProfile(mobile_network_operator_t mno, bool autoReset = false, bool urcNotification = false);
  /**
   * @brief Read the Mobile Network Operator (MNO) profile (AT+UMNOPROF?).
   *
   * @return The MNO profile. MNO_INVALID on failure.
   */
  mobile_network_operator_t getNetworkProfile(void);
  /** @brief The PDP types for setAPN() / getAPN(). */
  typedef enum
  {
    PDP_TYPE_INVALID = -1,
    PDP_TYPE_IP = 0,
    PDP_TYPE_NONIP = 1,
    PDP_TYPE_IPV4V6 = 2,
    PDP_TYPE_IPV6 = 3
  } IRIDIUM_9604_pdp_type;
  /**
   * @brief Set the Access Point Name for a PDP context (AT+CGDCONT).
   *
   * @param apn The Access Point Name.
   * @param cid The PDP context identifier.
   * @param pdpType The PDP type.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setAPN(sfe_string_t apn, uint8_t cid = 1, IRIDIUM_9604_pdp_type pdpType = PDP_TYPE_IP);         // Set the Access Point Name
  /**
   * @brief Read the Access Point Name and IP address for a PDP context (AT+CGDCONT?).
   *
   * @param cid The PDP context identifier.
   * @param apn Returns the Access Point Name.
   * @param ip Returns the IP address.
   * @param pdpType Returns the PDP type (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getAPN(int cid, sfe_string_t *apn, sfe_ip_address_t *ip, IRIDIUM_9604_pdp_type *pdpType = nullptr); // Return the apn and IP address for the chosen context identifier

  /**
   * @brief Read the SIM PIN status (AT+CPIN?).
   *
   * @param code Returns the SIM PIN status, e.g. "READY".
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSimStatus(sfe_string_t *code);
  /**
   * @brief Enter the SIM PIN (AT+CPIN).
   *
   * @param pin The SIM PIN.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSimPin(sfe_string_t pin);

  // SIM
  // Status report Mode:
  // Bit   States reported
  // 0     Reports the (U)SIM initialization status (<state>'s from 0 to 6 may be reported)
  // 1     Reports the (U)SIM phonebook initialization status (<state>'s from 7 to 8 may be reported)
  // 2     Reports the (U)SIM toolkit REFRESH proactive command execution result (<state>'s from 9 to 13 may be reported)
  // Note: For the SARA-R5: <state>=7, 8, 9, 10, 11, 12 and 13 are not reported.
  /**
   * @brief Set the SIM state reporting mode (AT+USIMSTAT). Bit 0 reports the (U)SIM initialization status (states 0 to 6). Bit 1 reports the phonebook initialization status (states 7 and 8). Bit 2 reports the SIM toolkit REFRESH result (states 9 to 13).
   *
   * @param mode The mode: a combination of bits 0 to 2.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSIMstateReportingMode(int mode);
  /**
   * @brief Read the SIM state reporting mode (AT+USIMSTAT?).
   *
   * @param mode Returns the mode.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSIMstateReportingMode(int *mode);

  /** @brief The layer 2 protocols for enterPPP(). */
  typedef enum
  {
    L2P_DEFAULT,
    L2P_PPP,
    L2P_M_HEX,
    L2P_M_RAW_IP,
    L2P_M_OPT_PPP
  } IRIDIUM_9604_l2p_t;
  /**
   * @brief Enter PPP mode (ATD*99***cid#).
   *
   * @param cid The PDP context identifier.
   * @param dialing_type_char The dialing type character (optional: 0 = none).
   * @param dialNumber The dial number. Default: 99.
   * @param l2p The layer 2 protocol.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t enterPPP(uint8_t cid = 1, char dialing_type_char = 0,
                                unsigned long dialNumber = 99, IRIDIUM_9604_l2p_t l2p = L2P_DEFAULT);

  /**
   * @brief Scan for the available network operators (AT+COPS=?). This can take up to 3 minutes.
   *
   * @param op Returns the operators. An array of maxOps operator_stats.
   * @param maxOps The size of the op array.
   * @return The number of operators found.
   */
  uint8_t getOperators(struct operator_stats *op, int maxOps = 3);
  /**
   * @brief Manually register with a network operator (AT+COPS=1).
   *
   * @param oper The operator - from getOperators().
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t registerOperator(struct operator_stats oper);
  /**
   * @brief Select the network operator automatically (AT+COPS=0).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t automaticOperatorSelection();
  /**
   * @brief Read the current network operator (AT+COPS?).
   *
   * @param oper Returns the operator name.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getOperator(sfe_string_t *oper);
  /**
   * @brief Deregister from the network operator (AT+COPS=2).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deregisterOperator(void);

  // Radio Access Technology (+URAT). New for the 9604
  // The module must be in minimum functionality (functionality(MINIMUM_FUNCTIONALITY)) to change the RAT,
  // and must be rebooted (functionality(SILENT_RESET_WITH_SIM) / reset()) for the change to take effect.
  // setRAT does all of this for you if autoReboot is true.
  /**
   * @brief Select the Radio Access Technology (AT+URAT): LTE Cat M1 or satellite. New for the 9604.
   *
   * The 9604 supports one RAT at a time. To change the RAT, the module must be in minimum functionality and must be rebooted for the change to take effect. If autoReboot is true, setRAT does this for you (AT+CFUN=0, AT+URAT, AT+CFUN=16). setRAT does nothing if the RAT is already selected.
   *
   * @param rat The radio access technology: IRIDIUM_9604_RAT_LTE_CAT_M1 or IRIDIUM_9604_RAT_SATELLITE.
   * @param autoReboot true to change to minimum functionality before, and to reboot after, changing the RAT.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setRAT(IRIDIUM_9604_rat_t rat, bool autoReboot = true);
  /**
   * @brief Read the selected Radio Access Technology (AT+URAT?). New for the 9604.
   *
   * @return The RAT. IRIDIUM_9604_RAT_INVALID on failure.
   */
  IRIDIUM_9604_rat_t getRAT(void);

  // SMS -- Short Messages Service
  /**
   * @brief Set the SMS message format (AT+CMGF).
   *
   * @param textMode The message format.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSMSMessageFormat(IRIDIUM_9604_message_format_t textMode = IRIDIUM_9604_MESSAGE_FORMAT_TEXT);
  /**
   * @brief Send an SMS message (AT+CMGS).
   *
   * @param number The destination phone number.
   * @param message The message text.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendSMS(sfe_string_t number, sfe_string_t message);
  /**
   * @brief Read the number of used and total SMS memory locations (AT+CPMS).
   *
   * @param used Returns the number of used memory locations.
   * @param total Returns the total number of memory locations.
   * @param memory The memory: "ME" (default), "SM" or "MT".
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getPreferredMessageStorage(int *used, int *total, sfe_string_t memory = "ME");
  /**
   * @brief Read an SMS message (AT+CMGR). Reading an empty location returns IRIDIUM_9604_ERROR_UNEXPECTED_RESPONSE.
   *
   * @param location The memory location.
   * @param unread Returns the status: "REC UNREAD", "REC READ", "STO UNSENT" or "STO SENT".
   * @param from Returns the originator.
   * @param dateTime Returns the date and time.
   * @param message Returns the message text.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t readSMSmessage(int location, sfe_string_t *unread, sfe_string_t *from, sfe_string_t *dateTime, sfe_string_t *message);
  /**
   * @brief Delete SMS message(s) (AT+CMGD).
   *
   * @param location The memory location. Ignored if deleteFlag is non-zero.
   * @param deleteFlag 0 = delete the message at location; 1 = all read; 2 = all read and sent; 3 = all read, sent and unsent; 4 = all.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteSMSmessage(int location, int deleteFlag = 0); // Default to deleting the single message at the specified location
  /**
   * @brief Delete all the read SMS messages from preferred storage (AT+CMGD=1,1).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteReadSMSmessages(void)           { return (deleteSMSmessage( 1, 1 )); }; // Delete all the read messages from preferred storage
  /**
   * @brief Delete all the read and sent SMS messages from preferred storage (AT+CMGD=1,2).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteReadSentSMSmessages(void)       { return (deleteSMSmessage( 1, 2 )); }; // Delete the read and sent messages from preferred storage
  /**
   * @brief Delete all the read, sent and unsent SMS messages from preferred storage (AT+CMGD=1,3).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteReadSentUnsentSMSmessages(void) { return (deleteSMSmessage( 1, 3 )); }; // Delete the read, sent and unsent messages from preferred storage
  /**
   * @brief Delete all the SMS messages from preferred storage, including the unread messages (AT+CMGD=1,4).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteAllSMSmessages(void)            { return (deleteSMSmessage( 1, 4 )); }; // Delete the read, sent, unsent and unread messages from preferred storage

  // V24 Control and V25ter (UART interface) AT commands
  /**
   * @brief Change the module's baud rate (AT+IPR). The library changes its own baud rate to match.
   *
   * @param baud The new baud rate.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setBaud(unsigned long baud);
  /**
   * @brief Enable or disable RTS/CTS hardware flow control (AT&K).
   *
   * @param value IRIDIUM_9604_ENABLE_FLOW_CONTROL or IRIDIUM_9604_DISABLE_FLOW_CONTROL.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setFlowControl(IRIDIUM_9604_flow_control_t value = IRIDIUM_9604_ENABLE_FLOW_CONTROL);

  /**
   * @brief GPIO pin map
   */
  typedef enum
  {
    GPIO1 = 16,
    GPIO2 = 23,
    GPIO3 = 24,
    GPIO4 = 25,
    GPIO5 = 42,
    GPIO6 = 19
  } IRIDIUM_9604_gpio_t;
  /**
   * @brief GPIO pin modes
   */
  typedef enum
  {
    GPIO_MODE_INVALID = -1,
    GPIO_OUTPUT = 0,
    GPIO_INPUT,
    NETWORK_STATUS,
    GNSS_SUPPLY_ENABLE,
    GNSS_DATA_READY,
    GNSS_RTC_SHARING,
    JAMMING_DETECTION,
    SIM_CARD_DETECTION,
    HEADSET_DETECTION,
    GSM_TX_BURST_INDICATION,
    MODULE_STATUS_INDICATION,
    MODULE_OPERATING_MODE_INDICATION,
    I2S_DIGITAL_AUDIO_INTERFACE,
    SPI_SERIAL_INTERFACE,
    MASTER_CLOCK_GENRATION,
    UART_INTERFACE,
    WIFI_ENABLE,
    RING_INDICATION = 18,
    LAST_GASP_ENABLE,
    EXTERNAL_GNSS_ANTENNA,
    TIME_PULSE_GNSS,
    TIME_PULSE_OUTPUT,
    TIMESTAMP,
    FAST_POWER_OFF,
    LWM2M_PULSE,
    HARDWARE_FLOW_CONTROL,
    ANTENNA_TUNING,
    EXT_GNSS_TIME_PULSE,
    EXT_GNSS_TIMESTAMP,
    DTR_MODE,
    KHZ_32768_OUT = 32,
    SAFE_MEMORY_POWER_OFF = 33,     ///< New for the 9604
    UPSV_CONTROL = 34,              ///< New for the 9604
    SATELLITE_GNSS_RX_INDICATION = 35,    ///< New for the 9604: Satellite / GNSS Rx indication
    SATELLITE_GNSS_RX_TX_INDICATION = 36, ///< New for the 9604: Satellite / GNSS Rx/Tx indication
    PAD_DISABLED = 255
  } IRIDIUM_9604_gpio_mode_t;
  /**
   * @brief Set the mode of a GPIO pin (AT+UGPIOC).
   *
   * @param gpio The GPIO pin.
   * @param mode The mode.
   * @param value The output value (GPIO_OUTPUT mode only).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setGpioMode(IRIDIUM_9604_gpio_t gpio, IRIDIUM_9604_gpio_mode_t mode, int value = 0);
  /**
   * @brief Read the mode of a GPIO pin (AT+UGPIOC?).
   *
   * @param gpio The GPIO pin.
   * @return The GPIO mode. GPIO_MODE_INVALID on failure.
   */
  IRIDIUM_9604_gpio_mode_t getGpioMode(IRIDIUM_9604_gpio_t gpio);

  // IP Transport Layer
  /**
   * @brief Open a TCP or UDP socket (AT+USOCR).
   *
   * @param protocol The protocol: IRIDIUM_9604_TCP or IRIDIUM_9604_UDP.
   * @param localPort The local port. 0 = automatic.
   * @return The socket number, or -1 on failure.
   */
  int socketOpen(IRIDIUM_9604_socket_protocol_t protocol, unsigned int localPort = 0); // Open a socket. Returns the socket number.
  /**
   * @brief Close a socket (AT+USOCL).
   *
   * @param socket The socket number.
   * @param timeout The timeout (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketClose(int socket, unsigned long timeout = IRIDIUM_9604_2_MIN_TIMEOUT); // Close the socket
  /**
   * @brief Connect a TCP socket to a remote host (AT+USOCO). Not required for UDP sockets.
   *
   * @param socket The socket number.
   * @param address The remote host name or IP address.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketConnect(int socket, const char *address, unsigned int port); // TCP - connect to a remote IP Address using the specified port. Not required for UDP sockets.
  /**
   * @brief Connect a TCP socket to a remote IP address (AT+USOCO). Not required for UDP sockets.
   *
   * @param socket The socket number.
   * @param address The remote host name or IP address.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketConnect(int socket, sfe_ip_address_t address, unsigned int port);
  // Write data to the specified socket. Works with binary data - but you must specify the data length when using the const char * version
  // Works with both TCP and UDP sockets - but socketWriteUDP is preferred for UDP and doesn't require socketOpen to be called first
  /**
   * @brief Write data to a TCP socket (AT+USOWR). OK for binary data if len is provided.
   *
   * @param socket The socket number.
   * @param str The data to write.
   * @param len The number of bytes to write. -1 = strlen(str).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketWrite(int socket, const char *str, int len = -1);
  /**
   * @brief Write data to a TCP socket (AT+USOWR). OK for binary data.
   *
   * @param socket The socket number.
   * @param str The data to write.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketWrite(int socket, sfe_string_t str); // OK for binary data
  // Write UDP data to the specified IP Address and port.
  // Works with binary data - but you must specify the data length when using the const char * versions
  // If you let len default to -1, strlen is used to calculate the data length - and will be incorrect for binary data
  /**
   * @brief Write data to a UDP socket (AT+USOST). OK for binary data if len is provided.
   *
   * @param socket The socket number.
   * @param address The remote host name or IP address.
   * @param port The port.
   * @param str The data to write.
   * @param len The number of bytes to write. -1 = strlen(str).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketWriteUDP(int socket, const char *address, int port, const char *str, int len = -1);
  /**
   * @brief Write data to a UDP socket (AT+USOST). OK for binary data if len is provided.
   *
   * @param socket The socket number.
   * @param address The remote host name or IP address.
   * @param port The port.
   * @param str The data to write.
   * @param len The number of bytes to write. -1 = strlen(str).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketWriteUDP(int socket, sfe_ip_address_t address, int port, const char *str, int len = -1);
  /**
   * @brief Write data to a UDP socket (AT+USOST). OK for binary data.
   *
   * @param socket The socket number.
   * @param address The remote host name or IP address.
   * @param port The port.
   * @param str The data to write.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketWriteUDP(int socket, sfe_string_t address, int port, sfe_string_t str);
  // Read data from the specified socket
  // Call socketReadAvailable first to determine how much data is available - or use the callbacks (triggered by URC's)
  // Works for both TCP and UDP - but socketReadUDP is preferred for UDP as it records the remote IP Address and port
  // bytesRead - if provided - will be updated with the number of bytes actually read. This could be less than length!
  /**
   * @brief Read data from a TCP socket (AT+USORD). Large reads are split into multiple AT commands.
   *
   * @param socket The socket number.
   * @param length The number of bytes to read.
   * @param readDest Where to store the data. Must be at least length bytes.
   * @param bytesRead Returns the number of bytes read (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketRead(int socket, int length, char *readDest, int *bytesRead = nullptr);
  // Return the number of bytes available (waiting to be read) on the chosen socket
  // Uses +USORD. Valid for both TCP and UDP sockets - but socketReadAvailableUDP is preferred for UDP
  /**
   * @brief Read the number of bytes waiting to be read from a TCP socket (AT+USORD=socket,0).
   *
   * @param socket The socket number.
   * @param length Returns the number of bytes available.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketReadAvailable(int socket, int *length);
  // Read data from the specified UDP port
  // Call socketReadAvailableUDP first to determine how much data is available - or use the callbacks (triggered by URC's)
  // The remote IP Address and port are returned via *remoteIPAddress and *remotePort (if not nullptr)
  // bytesRead - if provided - will be updated with the number of bytes actually read. This could be less than length!
  /**
   * @brief Read data from a UDP socket (AT+USORF), plus the remote IP address and port. Large reads are split into multiple AT commands.
   *
   * @param socket The socket number.
   * @param length The number of bytes to read.
   * @param readDest Where to store the data. Must be at least length bytes.
   * @param remoteIPAddress Returns the remote IP address (optional).
   * @param remotePort Returns the remote port (optional).
   * @param bytesRead Returns the number of bytes read (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketReadUDP(int socket, int length, char *readDest, sfe_ip_address_t *remoteIPAddress = nullptr, int *remotePort = nullptr, int *bytesRead = nullptr);
  // Return the number of bytes available (waiting to be read) on the chosen UDP socket
  /**
   * @brief Read the number of bytes waiting to be read from a UDP socket (AT+USORF=socket,0).
   *
   * @param socket The socket number.
   * @param length Returns the number of bytes available.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketReadAvailableUDP(int socket, int *length);
  // Start listening for a connection on the specified port. The connection is reported via the socket listen callback
  /**
   * @brief Listen for incoming connections on a socket (AT+USOLI). See setSocketListenCallback().
   *
   * @param socket The socket number.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketListen(int socket, unsigned int port);
  // Place the socket into direct link mode - making it easy to transfer binary data. Wait two seconds and then send +++ to exit the link.
  /**
   * @brief Switch a socket into direct link (transparent) mode (AT+USODL).
   *
   * @param socket The socket number.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketDirectLinkMode(int socket);
  // Configure when direct link data is sent
  /**
   * @brief Set the direct link time trigger (AT+UDCONF=5).
   *
   * @param socket The socket number.
   * @param timerTrigger The time trigger (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketDirectLinkTimeTrigger(int socket, unsigned long timerTrigger);
  /**
   * @brief Set the direct link data length trigger (AT+UDCONF=6).
   *
   * @param socket The socket number.
   * @param dataLengthTrigger The data length trigger (bytes).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketDirectLinkDataLengthTrigger(int socket, int dataLengthTrigger);
  /**
   * @brief Set the direct link character trigger (AT+UDCONF=7).
   *
   * @param socket The socket number.
   * @param characterTrigger The trigger character.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketDirectLinkCharacterTrigger(int socket, int characterTrigger);
  /**
   * @brief Set the direct link congestion timer (AT+UDCONF=8).
   *
   * @param socket The socket number.
   * @param congestionTimer The congestion timer (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketDirectLinkCongestionTimer(int socket, unsigned long congestionTimer);
  // Use +USOCTL (Socket control) to query the socket parameters
  /**
   * @brief Query the socket type: TCP or UDP (AT+USOCTL=socket,0).
   *
   * @param socket The socket number.
   * @param protocol Returns the socket protocol.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketType(int socket, IRIDIUM_9604_socket_protocol_t *protocol);
  /**
   * @brief Query the last socket error (AT+USOCTL=socket,1).
   *
   * @param socket The socket number.
   * @param error Returns the last error.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketLastError(int socket, int *error);
  /**
   * @brief Query the total number of bytes sent on a socket (AT+USOCTL=socket,2).
   *
   * @param socket The socket number.
   * @param total Returns the total number of bytes sent.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketTotalBytesSent(int socket, uint32_t *total);
  /**
   * @brief Query the total number of bytes received on a socket (AT+USOCTL=socket,3).
   *
   * @param socket The socket number.
   * @param total Returns the total number of bytes received.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketTotalBytesReceived(int socket, uint32_t *total);
  /**
   * @brief Query the remote IP address and port of a socket (AT+USOCTL=socket,4).
   *
   * @param socket The socket number.
   * @param address Returns the remote IP address.
   * @param port Returns the remote port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketRemoteIPAddress(int socket, sfe_ip_address_t *address, int *port);
  /**
   * @brief Query the status of a TCP socket (AT+USOCTL=socket,10).
   *
   * @param socket The socket number.
   * @param status Returns the TCP socket status.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketStatusTCP(int socket, IRIDIUM_9604_tcp_socket_status_t *status);
  /**
   * @brief Query the number of unacknowledged outgoing bytes on a TCP socket (AT+USOCTL=socket,11).
   *
   * @param socket The socket number.
   * @param total Returns the number of unacknowledged bytes.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t querySocketOutUnackData(int socket, uint32_t *total);
  // enable / disable socket securoty 
  /**
   * @brief Enable or disable SSL/TLS on a socket (AT+USOSEC).
   *
   * @param profile The profile number.
   * @param secure true to enable SSL/TLS.
   * @param secprofile The security profile. -1 = default.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t socketSetSecure(int profile, bool secure, int secprofile = -1);
  // Return the most recent socket error
  /**
   * @brief Read the last socket error (AT+USOER).
   *
   * @return The last socket error code.
   */
  int socketGetLastError();
  // Return the remote IP Address from the most recent socket listen indication (socket connection)
  // Use the socket listen callback to get the full address and port information
  /**
   * @brief The remote IP address from the most recent socket listen (+UUSOLI) URC.
   *
   * @return The remote IP address.
   */
  sfe_ip_address_t lastRemoteIP(void);

  // Ping
  /**
   * @brief Ping a remote host (AT+UPING). The results are delivered by the +UUPING URC: see setPingCallback().
   *
   * @param remote_host The remote host name or IP address.
   * @param retry The number of pings.
   * @param p_size The ping size (bytes).
   * @param timeout The timeout (ms).
   * @param ttl The time to live (hops).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t ping(sfe_string_t remote_host, int retry = 4, int p_size = 32, unsigned long timeout = 5000, int ttl = 32);

  // HTTP
  /**
   * @brief Reset an HTTP profile (AT+UHTTP=profile). The HTTP profile parameters are not saved in the non volatile memory.
   *
   * @param profile The profile number.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t resetHTTPprofile(int profile);                          // Reset the HTTP profile. Note: The configured HTTP profile parameters are not saved in the non volatile memory.
  /**
   * @brief Set the HTTP server IP address (AT+UHTTP=profile,0).
   *
   * @param profile The profile number.
   * @param address The server IP address.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPserverIPaddress(int profile, sfe_ip_address_t address); // Default: empty string
  /**
   * @brief Set the HTTP server name (AT+UHTTP=profile,1).
   *
   * @param profile The profile number.
   * @param server The server name.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPserverName(int profile, sfe_string_t server);          // Default: empty string
  /**
   * @brief Set the HTTP user name (AT+UHTTP=profile,2).
   *
   * @param profile The profile number.
   * @param username The user name.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPusername(int profile, sfe_string_t username);          // Default: empty string
  /**
   * @brief Set the HTTP password (AT+UHTTP=profile,3).
   *
   * @param profile The profile number.
   * @param password The password.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPpassword(int profile, sfe_string_t password);          // Default: empty string
  /**
   * @brief Enable or disable HTTP authentication (AT+UHTTP=profile,4).
   *
   * @param profile The profile number.
   * @param authenticate true to enable authentication.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPauthentication(int profile, bool authenticate);  // Default: no authentication
  /**
   * @brief Set the HTTP server port (AT+UHTTP=profile,5). Default: 80.
   *
   * @param profile The profile number.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPserverPort(int profile, int port);               // Default: 80
  /**
   * @brief Set an HTTP custom request header (AT+UHTTP=profile,9). Format: "0:Content-Type:application/json".
   *
   * @param profile The profile number.
   * @param header The custom header.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPcustomHeader(int profile, sfe_string_t header);        // Default: format 0:Content-Type:application/json"
  /**
   * @brief Enable or disable HTTPS (AT+UHTTP=profile,6). Default: disabled (HTTP on port 80).
   *
   * @param profile The profile number.
   * @param secure true to enable SSL/TLS.
   * @param secprofile The security profile. -1 = default.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setHTTPsecure(int profile, bool secure, int secprofile = -1);  // Default: disabled (HTTP on port 80). Set to true for HTTPS on port 443
  // TO DO: Add custom request headers
  /**
   * @brief Read the most recent HTTP protocol error for a profile (AT+UHTTPER).
   *
   * @param profile The profile number.
   * @param error_class Returns the error class.
   * @param error_code Returns the error code.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getHTTPprotocolError(int profile, int *error_class, int *error_code); // Read the most recent HTTP protocol error for this profile
  /**
   * @brief Send an HTTP GET request (AT+UHTTPC=profile,1). The response is written to a file in the module's file system. The result is delivered by the +UUHTTPCR URC: see setHTTPCommandCallback().
   *
   * @param profile The profile number.
   * @param path The path, e.g. "/update".
   * @param responseFilename The file (in the module's file system) the response will be written to.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendHTTPGET(int profile, sfe_string_t path, sfe_string_t responseFilename);
  /**
   * @brief Send an HTTP POST request with data (AT+UHTTPC=profile,5). The response is written to a file in the module's file system. The result is delivered by the +UUHTTPCR URC.
   *
   * @param profile The profile number.
   * @param path The path, e.g. "/update".
   * @param responseFilename The file (in the module's file system) the response will be written to.
   * @param data The data.
   * @param httpContentType The content type.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendHTTPPOSTdata(int profile, sfe_string_t path, sfe_string_t responseFilename, sfe_string_t data, IRIDIUM_9604_http_content_types_t httpContentType);
  /**
   * @brief Send an HTTP POST request with the contents of a file (AT+UHTTPC=profile,4). The response is written to a file in the module's file system. The result is delivered by the +UUHTTPCR URC.
   *
   * @param profile The profile number.
   * @param path The path, e.g. "/update".
   * @param responseFilename The file (in the module's file system) the response will be written to.
   * @param requestFile The file (in the module's file system) containing the data to POST.
   * @param httpContentType The content type.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendHTTPPOSTfile(int profile, sfe_string_t path, sfe_string_t responseFilename, sfe_string_t requestFile, IRIDIUM_9604_http_content_types_t httpContentType);

  /**
   * @brief Save, restore or reset the MQTT profile in non volatile memory (AT+UMQTTNV).
   *
   * @param parameter The parameter.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t nvMQTT(IRIDIUM_9604_mqtt_nv_parameter_t parameter);
  /**
   * @brief Set the MQTT client ID (AT+UMQTT=0).
   *
   * @param clientId The client ID.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setMQTTclientId(const sfe_string_t& clientId);
  /**
   * @brief Set the MQTT broker name and port (AT+UMQTT=2).
   *
   * @param serverName The server name.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setMQTTserver(const sfe_string_t& serverName, int port);
  /**
   * @brief Set the MQTT user name and password (AT+UMQTT=4).
   *
   * @param userName The user name.
   * @param pwd The password.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setMQTTcredentials(const sfe_string_t& userName, const sfe_string_t& pwd);
  /**
   * @brief Enable or disable MQTT over TLS (AT+UMQTT=11).
   *
   * @param secure true to enable SSL/TLS.
   * @param secprofile The security profile. -1 = default.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setMQTTsecure(bool secure, int secprofile = -1);
  /**
   * @brief Connect to the MQTT broker (AT+UMQTTC=1). The result is delivered by the +UUMQTTC URC: see setMQTTCommandCallback().
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t connectMQTT(void);
  /**
   * @brief Disconnect from the MQTT broker (AT+UMQTTC=0).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t disconnectMQTT(void);
  /**
   * @brief Subscribe to an MQTT topic (AT+UMQTTC=4).
   *
   * @param max_Qos The maximum QoS.
   * @param topic The topic.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t subscribeMQTTtopic(int max_Qos, const sfe_string_t& topic);
  /**
   * @brief Unsubscribe from an MQTT topic (AT+UMQTTC=5).
   *
   * @param topic The topic.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t unsubscribeMQTTtopic(const sfe_string_t& topic);
  /**
   * @brief Read an MQTT message which has been received on a subscribed topic (AT+UMQTTC=6).
   *
   * @param pQos Returns the QoS.
   * @param pTopic Returns the topic.
   * @param readDest Where to store the message.
   * @param readLength The size of readDest.
   * @param bytesRead Returns the number of bytes read.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t readMQTT(int* pQos, sfe_string_t* pTopic, uint8_t *readDest, int readLength, int *bytesRead);
  /**
   * @brief Publish a text message to an MQTT topic (AT+UMQTTC=2).
   *
   * @param topic The topic.
   * @param msg The message.
   * @param qos The QoS.
   * @param retain true to retain the message.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t mqttPublishTextMsg(const sfe_string_t& topic, const char * const msg, uint8_t qos = 0, bool retain = false);
  /**
   * @brief Publish a binary message to an MQTT topic (AT+UMQTTC=9).
   *
   * @param topic The topic.
   * @param msg The message.
   * @param msg_len The message length (bytes).
   * @param qos The QoS.
   * @param retain true to retain the message.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t mqttPublishBinaryMsg(const sfe_string_t& topic, const char * const msg, size_t msg_len, uint8_t qos = 0, bool retain = false);
  /**
   * @brief Publish the contents of a file to an MQTT topic (AT+UMQTTC=3).
   *
   * @param topic The topic.
   * @param filename The file (in the module's file system) containing the message.
   * @param qos The QoS.
   * @param retain true to retain the message.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t mqttPublishFromFile(const sfe_string_t& topic, const sfe_string_t& filename, uint8_t qos = 0, bool retain = false);
  /**
   * @brief Read the most recent MQTT protocol error (AT+UMQTTER).
   *
   * @param error_code Returns the error code.
   * @param error_code2 Returns the second error code.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getMQTTprotocolError(int *error_code, int *error_code2);

  // FTP
  /**
   * @brief Set the FTP server name (AT+UFTP=1).
   *
   * @param serverName The server name.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setFTPserver(const sfe_string_t& serverName);
  /**
   * @brief Set the FTP inactivity timeout and the command and data linger times (AT+UFTP).
   *
   * @param timeout The inactivity timeout (s).
   * @param cmd_linger The command linger time (s).
   * @param data_linger The data linger time (s).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setFTPtimeouts(const unsigned int timeout, const unsigned int cmd_linger, const unsigned int data_linger);
  /**
   * @brief Set the FTP user name and password (AT+UFTP=2,3).
   *
   * @param userName The user name.
   * @param pwd The password.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setFTPcredentials(const sfe_string_t& userName, const sfe_string_t& pwd);
  /**
   * @brief Connect to the FTP server (AT+UFTPC=1). The result is delivered by the +UUFTPCR URC: see setFTPCommandCallback().
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t connectFTP(void);
  /**
   * @brief Disconnect from the FTP server (AT+UFTPC=0).
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t disconnectFTP(void);
  /**
   * @brief Download a file from the FTP server into the module's file system (AT+UFTPC=4).
   *
   * @param filename The file name (in the module's file system).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t ftpGetFile(const sfe_string_t& filename);
  /**
   * @brief Read the most recent FTP protocol error (AT+UFTPER).
   *
   * @param error_code Returns the error code.
   * @param error_code2 Returns the second error code.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getFTPprotocolError(int *error_code, int *error_code2);

  // Configure security profiles
  /**
   * @brief Reset a security profile (AT+USECPRF=profile).
   *
   * @note +USECPRF is referenced, but has no section of its own, in the Iridium 9604 AT commands manual.
   *
   * @param secprofile The security profile. -1 = default.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t resetSecurityProfile(int secprofile);
  /**
   * @brief Configure a security profile parameter with a string value (AT+USECPRF).
   *
   * @note +USECPRF is referenced, but has no section of its own, in the Iridium 9604 AT commands manual.
   *
   * @param secprofile The security profile. -1 = default.
   * @param parameter The parameter.
   * @param value The value.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t configSecurityProfileString(int secprofile, IRIDIUM_9604_sec_profile_parameter_t parameter, sfe_string_t value);
  /**
   * @brief Configure a security profile parameter with an integer value (AT+USECPRF).
   *
   * @note +USECPRF is referenced, but has no section of its own, in the Iridium 9604 AT commands manual.
   *
   * @param secprofile The security profile. -1 = default.
   * @param parameter The parameter.
   * @param value The value.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t configSecurityProfile(int secprofile, IRIDIUM_9604_sec_profile_parameter_t parameter, int value);
  /**
   * @brief Import or remove a certificate or key (AT+USECMNG).
   *
   * @note +USECMNG is referenced, but has no section of its own, in the Iridium 9604 AT commands manual.
   *
   * @param opcode The operation.
   * @param parameter The parameter.
   * @param name The internal name of the certificate / key.
   * @param data The certificate / key data.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSecurityManager(IRIDIUM_9604_sec_manager_opcode_t opcode, IRIDIUM_9604_sec_manager_parameter_t parameter, sfe_string_t name, sfe_string_t data);

  // PDP (Packet Data Protocol) contexts - the cellular data connection
  // The Iridium 9604 does not support the SARA-R5's u-blox data profiles (AT+UPSD, AT+UPSDA and AT+UPSND), so the
  // SARA-R5 library's setPDPconfiguration(), performPDPaction(), getNetworkAssignedIPAddress() and setPSDActionCallback()
  // have been removed. The 9604's internal TCP/IP stack (sockets, ping, DNS, HTTP, MQTT) uses a single PDP context: the one
  // set by AT+UDCONF=19 (factory value: cid 1, the default EPS bearer, which the network activates during the LTE attach).
  // Use getDefaultPDPcontext(), getPDPcontextState(), activatePDPcontext() and getPDPaddress() instead.
  /**
   * @brief Read the PDP context used by the internal TCP/IP stack (AT+UDCONF=19).
   *
   * The factory value is cid 1: the default EPS bearer, activated during the LTE attach.
   *
   * @param cid Returns the PDP context identifier.
   * @param preferredProtocol Optional: returns the preferred protocol type (0 = IPv4, 1 = IPv6) used when the context is IPv4v6.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getDefaultPDPcontext(int *cid, int *preferredProtocol = nullptr);
  /**
   * @brief Read whether a PDP context is active (AT+CGACT?).
   *
   * @param cid The PDP context identifier.
   * @param active Returns true if the context is active. False if it is not active, or not defined.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getPDPcontextState(int cid, bool *active);
  /**
   * @brief Activate or deactivate a PDP context (AT+CGACT).
   *
   * @param status true to activate, false to deactivate.
   * @param cid The PDP context identifier. -1 = all.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t activatePDPcontext(bool status, int cid = -1);                // Activates or deactivates the specified PDP context. Default to all (cid = -1)
  /**
   * @brief Read the IP address of a PDP context (AT+CGPADDR=<cid>).
   *
   * Replaces the SARA-R5 library's getNetworkAssignedIPAddress() (AT+UPSND), which the Iridium 9604 does not support.
   * Only an IPv4 address is returned. (For an IPv4v6 context, the IPv4 address is the first one.)
   *
   * @param cid The PDP context identifier. Use getDefaultPDPcontext() to find the context used by the internal TCP/IP stack.
   * @param address Returns the IP address. 0.0.0.0 if the context has no IPv4 address.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getPDPaddress(int cid, sfe_ip_address_t *address);

  // GNSS
  // The gnss_system_t and gnss_aiding_mode_t enums are now global (IRIDIUM_9604_gnss_system_t and
  // IRIDIUM_9604_gnss_aiding_mode_t - see Iridium_9604_typedefs.h). These typedefs keep the old names.
  // To combine GNSS systems, cast the sum: (gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_GALILEO)
  typedef IRIDIUM_9604_gnss_system_t gnss_system_t; ///< The GNSS system type. (Retained for SARA-R5 compatibility.)
  typedef IRIDIUM_9604_gnss_aiding_mode_t gnss_aiding_mode_t; ///< The GNSS aiding mode type. (Retained for SARA-R5 compatibility.)
  /**
   * @brief Check if the GNSS is powered on (AT+UGPS?).
   *
   * @return true if the GNSS is on.
   */
  bool isGPSon(void);
  /**
   * @brief Power the GNSS on or off (AT+UGPS). On the Iridium 9604 the GNSS may already be on - the satellite stack uses it to find its location. gpsPower does nothing if the GNSS is already in the requested state.
   *
   * The NMEA messages are sent to the UART which started the GNSS.
   *
   * @param enable true to power the GNSS on, false to power it off.
   * @param gnss_sys The GNSS systems to use: a combination of GNSS_SYSTEM_GPS etc.
   * @param gnss_aiding The aiding mode: GNSS_AIDING_MODE_NONE etc.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsPower(bool enable = true,
                                gnss_system_t gnss_sys = GNSS_SYSTEM_GPS,
                                gnss_aiding_mode_t gnss_aiding = GNSS_AIDING_MODE_AUTOMATIC);

  // Note: gpsEnableRmc(), gpsGetRmc() and parseGPRMCString() have been removed. They used the deprecated +UGRMC command.
  // Use the NMEA methods instead (see "GNSS NMEA" below): e.g. setNMEAoutput("RMC", 1, IRIDIUM_9604_NMEA_OUTPUT_URC) and
  // setNmeaCallbackPtr("RMC", &callback); or getNMEA("RMC") and getNMEAfield("RMC", "lat", value).

  // +ULOC is not documented in the Iridium 9604 AT commands manual (v1.5 BETA). gpsRequest is retained but may not be supported.
  /**
   * @brief Request the location (AT+ULOC). The result is delivered by the +UULOC URC: see setGpsReadCallback().
   *
   * @note This command is not documented in the Iridium 9604 AT commands manual. It is retained from the SARA-R5 library.
   *
   * @param timeout The timeout (s).
   * @param accuracy The target accuracy (m).
   * @param detailed true for detailed results.
   * @param sensor The time source sensor.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsRequest(unsigned int timeout, uint32_t accuracy, bool detailed = true, unsigned int sensor = 3);

  //CellLocate
  /**
   * @brief Configure the u-blox AssistNow aiding server (AT+UGSRV).
   *
   * @param primaryServer The primary server. nullptr or "" to keep the stored server (the factory-programmed server).
   * @param secondaryServer The secondary server. nullptr or "" to keep the stored server.
   * @param authToken The AssistNow authentication token.
   * @param days The number of days of data.
   * @param period The period (weeks).
   * @param resolution The resolution (days).
   * @param gnssTypes The GNSS systems.
   * @param mode The mode.
   * @param dataType The data type.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsAidingServerConf(const char *primaryServer, const char *secondaryServer, const char *authToken,
                                      unsigned int days = 14, unsigned int period = 4, unsigned int resolution = 1,
                                      unsigned int gnssTypes = 65, unsigned int mode = 0, unsigned int dataType = 15);

  // GNSS state, aiding and UBX - new for the Iridium 9604 library. The 9604 contains a u-blox M10 GNSS
  /**
   * @brief Read the GNSS state (AT+UGPS?).
   *
   * @param on Returns true if the GNSS is powered on.
   * @param aiding If not nullptr, returns the aiding mode (IRIDIUM_9604_gnss_aiding_mode_t values added together). 0 if off.
   * @param systems If not nullptr, returns the GNSS systems (IRIDIUM_9604_gnss_system_t values added together). 0 if off.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsGetState(bool *on, int *aiding = nullptr, int *systems = nullptr);
  /**
   * @brief Power the GNSS on with the chosen aiding mode and GNSS systems (AT+UGPS=1,\<aid_mode\>,\<GNSS_systems\>).
   *
   * Unlike gpsPower(), this changes the aiding mode and systems if the GNSS is already on. (The aiding mode can be
   * changed without powering off the GNSS. If only the systems are changing, the GNSS is powered off and on again: the
   * module does not allow that while the GNSS is on.) Does nothing if the GNSS is already on with the same aiding mode and systems.
   * (The module may add QZSS L1S (256) itself: it is ignored in that check, unless requested.)
   * Note: the u-blox M10 can track up to four major GNSS, but (firmware SPG 5.10) GLONASS and BeiDou B1I can not be
   * used together. If the combination is not supported, the module selects its own. Check with gpsGetState().
   *
   * @param gnss_aiding The aiding mode: IRIDIUM_9604_gnss_aiding_mode_t values added together (cast the sum).
   * @param gnss_sys The GNSS systems: IRIDIUM_9604_gnss_system_t values added together (cast the sum).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsSetAiding(gnss_aiding_mode_t gnss_aiding,
                                    gnss_system_t gnss_sys = (gnss_system_t)(GNSS_SYSTEM_GPS | GNSS_SYSTEM_SBAS));
  /**
   * @brief Request a GNSS aiding operation (AT+UGAOS): e.g. download the AssistNow Online data into the GNSS.
   *
   * The AssistNow requests need the LTE-M connection, and the token set with gpsAidingServerConf(). The command
   * returns when the data is valid or an error occurs. With setGNSSAidingIndication(true), the result is also
   * reported by the +UUGIND URC (see setGNSSAidingCallback()).
   *
   * @param request The request: GNSS_AIDING_REQUEST_ASSISTNOW_ONLINE etc.
   * @param timeout The timeout (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t gpsRequestAiding(IRIDIUM_9604_gnss_aiding_request_t request, unsigned long timeout = IRIDIUM_9604_2_MIN_TIMEOUT);
  /**
   * @brief Enable or disable the assisted GNSS indication URC (AT+UGIND). See setGNSSAidingCallback().
   *
   * @param enable true to enable the +UUGIND URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setGNSSAidingIndication(bool enable = true);
  /**
   * @brief Send a UBX message to the GNSS, as a hex string, and return its response (AT+UGUBX).
   *
   * The GNSS must be on. The module calculates the checksum, so the last two bytes can be anything. Spaces are allowed.
   * A poll returns the requested message; a configuration message returns UBX-ACK-ACK or -NAK; an input message
   * returns nothing ("no message"). If the GNSS returns more than one message, only the first is returned.
   * The length of ubxHex is limited by the AT command line length.
   *
   * @param ubxHex The UBX message in hex: e.g. "B5620A0400000E34" (poll UBX-MON-VER).
   * @param responseHex If not nullptr, returns the response message in hex (spaces removed). Empty if there is no response.
   * @param responseHexSize The size of responseHex (including the NULL).
   * @param timeout The timeout (ms). The module times out after 10 s.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendUBX(const char *ubxHex, char *responseHex = nullptr, size_t responseHexSize = 0,
                               unsigned long timeout = IRIDIUM_9604_10_SEC_TIMEOUT + 1000);
  /**
   * @brief Send a UBX message to the GNSS and return its response, as bytes (AT+UGUBX). See sendUBX().
   *
   * @param msgClass The UBX message class: e.g. 0x0A (MON).
   * @param msgId The UBX message ID: e.g. 0x04 (VER).
   * @param payload The payload. nullptr if payloadLen is 0 (e.g. for a poll).
   * @param payloadLen The payload length.
   * @param response If not nullptr, returns the complete response message: 0xB5 0x62, class, ID, length (2 bytes,
   * little-endian), payload, checksum (2 bytes).
   * @param responseSize The size of response.
   * @param responseLen If not nullptr, returns the number of bytes stored in response. 0 if there is no response.
   * @param timeout The timeout (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendUBXmessage(uint8_t msgClass, uint8_t msgId, const uint8_t *payload, uint16_t payloadLen,
                                      uint8_t *response = nullptr, size_t responseSize = 0, size_t *responseLen = nullptr,
                                      unsigned long timeout = IRIDIUM_9604_10_SEC_TIMEOUT + 1000);

  // File system
  // TO DO: add full support for file tags. Default tag to USER
  /**
   * @brief Read the contents of a file from the module's file system (AT+URDFILE). OK for text files, but will fail with binary files (containing NULLs) on some platforms.
   *
   * @param filename The file name (in the module's file system).
   * @param contents Returns the file contents.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getFileContents(sfe_string_t filename, sfe_string_t *contents); // OK for text files. But will fail with binary files (containing \0) on some platforms.
  /**
   * @brief Read the contents of a file from the module's file system (AT+URDFILE). OK for binary files. Make sure contents can hold the entire file: get the size first with getFileSize().
   *
   * @param filename The file name (in the module's file system).
   * @param contents Returns the file contents.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getFileContents(sfe_string_t filename, char *contents); // OK for binary files. Make sure contents can hold the entire file. Get the size first with getFileSize.
  /**
   * @brief Read a block of data from a file in the module's file system (AT+URDBLOCK). OK for binary files. Make sure buffer can hold requestedLength bytes.
   *
   * @param filename The file name (in the module's file system).
   * @param buffer Where to store the data. Must hold requestedLength bytes.
   * @param offset The offset into the file.
   * @param requestedLength The number of bytes to read.
   * @param bytesRead Returns the number of bytes read.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getFileBlock(const sfe_string_t& filename, char* buffer, size_t offset, size_t requestedLength, size_t& bytesRead); // OK for binary files. Make sure buffer can hold the requested block size.

  // Append data to a file, delete file first to not appends the data.
  /**
   * @brief Append data to a file in the module's file system (AT+UDWNFILE). The file is created if it does not exist.
   *
   * @param filename The file name (in the module's file system).
   * @param str The data to append.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t appendFileContents(sfe_string_t filename, sfe_string_t str);
  /**
   * @brief Append binary data to a file in the module's file system (AT+UDWNFILE). The file is created if it does not exist.
   *
   * @param filename The file name (in the module's file system).
   * @param str The data to append.
   * @param len The number of bytes to append.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t appendFileContents(sfe_string_t filename, const char *str, int len);
  /**
   * @brief Read the size of a file in the module's file system (AT+ULSTFILE).
   *
   * @param filename The file name (in the module's file system).
   * @param size Returns the file size (bytes).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getFileSize(sfe_string_t filename, int *size);
  /**
   * @brief Delete a file from the module's file system (AT+UDELFILE).
   *
   * @param filename The file name (in the module's file system).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t deleteFile(sfe_string_t filename);


  // Functionality
  /**
   * @brief Set the module functionality (AT+CFUN).
   *
   * @param function The functionality.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t functionality(IRIDIUM_9604_functionality_t function = FULL_FUNCTIONALITY);

  // Send a custom command with an expected (potentially partial) response, store entire response
  /**
   * @brief Send a custom AT command and wait for the expected response.
   *
   * @param command The AT command, without the "AT".
   * @param expectedResponse The expected response.
   * @param responseDest Where to store the response. Must be large enough.
   * @param commandTimeout The timeout (ms).
   * @param at true to prefix the command with "AT".
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendCustomCommandWithResponse(const char *command, const char *expectedResponse,
                                                     char *responseDest, unsigned long commandTimeout = IRIDIUM_9604_STANDARD_RESPONSE_TIMEOUT, bool at = true);

  // ===========================================================================================
  // GNSS NMEA (+UGNMEA and the +UUGNMEA URC) - new for the 9604
  //
  // The NMEA message classes (DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST, GSV, RMC, VLW, VTG, ZDA) are
  // based on the GNSS v4 NMEA message classes: each field can be extracted by name. See the
  // src/nmeaMessages folder for the field names.
  //
  // The GNSS must be powered on (gpsPower()) on the same UART as the library: the module sends the
  // +UUGNMEA URCs to the terminal on which GNSS was started with AT+UGPS.
  // ===========================================================================================

  // Configure one NMEA message: AT+UGNMEA=<tag>,<rate>,<output>
  // msgId: "DTM", "GBS", "GGA", "GLL", "GNS", "GRS", "GSA", "GST", "GSV", "RMC", "VLW", "VTG" or "ZDA"
  // rate: the number of navigation solutions per message. 0 disables the message
  // output: a combination of IRIDIUM_9604_NMEA_OUTPUT_MEMORY (1), IRIDIUM_9604_NMEA_OUTPUT_URC (2) and IRIDIUM_9604_NMEA_OUTPUT_UART (4)
  /**
   * @brief Configure the output of one NMEA message (AT+UGNMEA). New for the 9604.
   *
   * Output IRIDIUM_9604_NMEA_OUTPUT_URC (2) sends the message as a +UUGNMEA URC. Output IRIDIUM_9604_NMEA_OUTPUT_MEMORY (1) stores it in the module memory, for polling with pollNMEA() / getNMEA().
   *
   * @param msgId The NMEA message ID, e.g. "RMC". (Without the talker ID.)
   * @param rate The output rate: every rate seconds. 0 = disabled. Default: 1.
   * @param output The output: IRIDIUM_9604_NMEA_OUTPUT_DISABLED (0), IRIDIUM_9604_NMEA_OUTPUT_MEMORY (1) or IRIDIUM_9604_NMEA_OUTPUT_URC (2).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setNMEAoutput(const char *msgId, uint8_t rate = 1, uint8_t output = IRIDIUM_9604_NMEA_OUTPUT_URC);
  // Configure all thirteen NMEA messages with the same rate and output
  /**
   * @brief Configure the output of all 13 NMEA messages (AT+UGNMEA). Returns the first error, but tries every message.
   *
   * @param rate The output rate: every rate seconds. 0 = disabled. Default: 1.
   * @param output The output: IRIDIUM_9604_NMEA_OUTPUT_DISABLED (0), IRIDIUM_9604_NMEA_OUTPUT_MEMORY (1) or IRIDIUM_9604_NMEA_OUTPUT_URC (2).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setAllNMEAoutput(uint8_t rate = 1, uint8_t output = IRIDIUM_9604_NMEA_OUTPUT_URC);
  // Disable all thirteen NMEA messages
  /**
   * @brief Disable the output of all 13 NMEA messages.
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t disableAllNMEA(void) { return setAllNMEAoutput(0, IRIDIUM_9604_NMEA_OUTPUT_DISABLED); }
  // Read the configuration of one NMEA message: AT+UGNMEA=<tag>
  /**
   * @brief Read the output configuration of one NMEA message (AT+UGNMEA?).
   *
   * @param msgId The NMEA message ID, e.g. "RMC". (Without the talker ID.)
   * @param rate Returns the rate.
   * @param output Returns the output.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getNMEAoutput(const char *msgId, uint8_t *rate, uint8_t *output);

  // Read (and empty) the module's NMEA memory buffer: AT+UGNMEA?
  // Every valid NMEA message in the buffer is processed: stored for getNMEA / getNMEAfield and passed to any callbacks.
  /**
   * @brief Poll the NMEA messages stored in the module memory (AT+UGNMEA?). The messages are processed as if they had arrived as URCs.
   *
   * The module empties its NMEA buffer each time it is read. The buffer can hold many messages: each one is processed as it arrives, so there is no size limit and the newest message is always the one stored.
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t pollNMEA(void);

  /**
   * @brief Set the module clock (+CCLK) from the GNSS UTC time (AT+UGTMR).
   *
   * In the satellite RAT, nothing else sets the module clock: the cellular network time (NITZ) is not available.
   * The GNSS must be on and must have a valid time. Set the time zone first with setGNSSTimeZone() if required.
   *
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setClockFromGNSS(void);
  /**
   * @brief Set the time zone used when the module clock is set from the GNSS (AT+UGTMR=\<time_zone\>).
   *
   * @param timeZone The time zone in quarter hours (as +CCLK): -96 to 96. The factory-programmed value is 0 (UTC).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setGNSSTimeZone(int timeZone);

  // Has fresh data arrived for this NMEA message? ("One-shot": returns true once per message)
  // If the message is not enabled for URC output (setNMEAoutput) and pollIfNoURC is true, pollNMEA is called first.
  // Call bufferedPoll regularly to process the +UUGNMEA URCs.
  /**
   * @brief Get a fresh copy of an NMEA message. Returns true if fresh data has arrived (as a URC, or by polling) since the last call.
   *
   * @param msgId The NMEA message ID, e.g. "RMC". (Without the talker ID.)
   * @param pollIfNoURC If true, poll the module (AT+UGNMEA?) if no fresh data has arrived as a URC.
   * @return true if fresh data is available.
   */
  bool getNMEA(const char *msgId, bool pollIfNoURC = true);
  // Extract one field (by name) from the most recent copy of the message. Returns false if the field is empty or not found
  /**
   * @brief Get one field of an NMEA message, by name. Calls getNMEA() first.
   *
   * @param msgId The NMEA message ID, e.g. "RMC". (Without the talker ID.)
   * @param field The field name, e.g. "lat".
   * @param value Returns the field value.
   * @return true if fresh data is available and the field was found.
   */
  bool getNMEAfield(const char *msgId, const char *field, sfe_string_t &value);
  // Mark the message data as stale
  /**
   * @brief Mark the stored copy of an NMEA message as stale.
   *
   * @param msgId The NMEA message ID, e.g. "GGA".
   */
  void flushNMEA(const char *msgId);

  // NMEA callbacks - as GNSS v4. The callback is called by checkCallbacks (and so by bufferedPoll) each time the message arrives
  // Note: this does not enable the message. Call setNMEAoutput too.
  /**
   * @brief Register (or clear, with nullptr) the callback for an NMEA message. The callback is called by checkCallbacks() / bufferedPoll() when the message arrives.
   *
   * @param msgId The NMEA message ID, e.g. "RMC". (Without the talker ID.)
   * @param callbackPointerPtr The callback. nullptr clears the callback.
   * @return true on success; false if msgId is not supported.
   */
  bool setNmeaCallbackPtr(const char *msgId, void (*callbackPointerPtr)(nmeaCallbackDataCommon_t *));
  // Factory: hands back the opaque per-message object a callback's nmeaCallbackDataCommon_t* points at
  /**
   * @brief Get the nmeaMessage from inside an NMEA callback.
   *
   * @param theData The callback data pointer passed to the callback.
   * @return The nmeaMessage.
   */
  nmeaMessage *getNmeaMessagePtr(nmeaCallbackDataCommon_t *theData);
  // Extract a named field from the message a callback just fired for (reads its callback copy)
  /**
   * @brief Get one field of an NMEA message, by name, from inside an NMEA callback.
   *
   * @param theMessage The NMEA message - from getNmeaMessagePtr() or getNmeaMessageByName().
   * @param fieldName The field name, e.g. "lat".
   * @return The field value. Empty if the field was not found.
   */
  sfe_string_t getNmeaMessageFieldCallback(nmeaMessage *theMessage, const char *fieldName);
  // Extract a named field from the message's most recent copy
  /**
   * @brief Get one field of the stored copy of an NMEA message, by name. Call getNMEA() first.
   *
   * @param theMessage The NMEA message - from getNmeaMessagePtr() or getNmeaMessageByName().
   * @param fieldName The field name, e.g. "lat".
   * @return The field value. Empty if the field was not found.
   */
  sfe_string_t getNmeaMessageField(nmeaMessage *theMessage, const char *fieldName);
  // Extract a named field from repeated block 'blockIndex' of a variable-length message (GSV) - callback copy
  /**
   * @brief Get one field from a repeated block of an NMEA message (e.g. GSV), by name, from inside an NMEA callback.
   *
   * @param theMessage The NMEA message - from getNmeaMessagePtr() or getNmeaMessageByName().
   * @param blockIndex The block index (0 = the first block).
   * @param fieldName The field name, e.g. "lat".
   * @return The field value. Empty if the field was not found.
   */
  sfe_string_t getNmeaMessageBlockFieldCallback(nmeaMessage *theMessage, uint16_t blockIndex, const char *fieldName);
  // Extract a named field from repeated block 'blockIndex' of a variable-length message (GSV) - most recent copy
  /**
   * @brief Get one field from a repeated block of the stored copy of an NMEA message (e.g. GSV), by name.
   *
   * @param theMessage The NMEA message - from getNmeaMessagePtr() or getNmeaMessageByName().
   * @param blockIndex The block index (0 = the first block).
   * @param fieldName The field name, e.g. "lat".
   * @return The field value. Empty if the field was not found.
   */
  sfe_string_t getNmeaMessageBlockField(nmeaMessage *theMessage, uint16_t blockIndex, const char *fieldName);
  // Find the registered message object by name ("GGA" etc.). nullptr if not found
  /**
   * @brief Find an NMEA message object by its message ID.
   *
   * @param msgId The NMEA message ID, e.g. "GGA".
   * @return The nmeaMessage, or nullptr if msgId is not supported.
   */
  nmeaMessage *getNmeaMessageByName(const char *msgId) { return nmeaMessages.find(msgId); }

  // Process one NMEA sentence: check the checksum, store it, queue the callback. Called by the +UUGNMEA URC handler
  // and by pollNMEA. You can call this yourself to process NMEA data from another source.
  /**
   * @brief Process one NMEA sentence: check the checksum, store it and queue it for the callback. Called by the +UUGNMEA URC handler and by pollNMEA().
   *
   * @param sentence The NMEA sentence: $ to the checksum, without the CR LF.
   * @param length The sentence length.
   * @return true if the sentence was valid and was processed.
   */
  bool processNMEA(const char *sentence, size_t length);

  // ===========================================================================================
  // Satellite (Iridium SBD) - section 26 of the 9604 AT commands manual - new for the 9604
  //
  // Select the satellite RAT first: setRAT(IRIDIUM_9604_RAT_SATELLITE)
  // ===========================================================================================

  // +USATSN: the satellite serial number (6 alphanumeric characters) and the 15 digit satellite (SBD) IMEI
  /**
   * @brief Read the satellite serial number and the satellite (SBD) IMEI (AT+USATSN).
   *
   * @param serialNumber Returns the satellite serial number (6 alphanumeric characters).
   * @param sbdIMEI Returns the 15 digit satellite (SBD) IMEI.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSatelliteSerialNumber(sfe_string_t *serialNumber, sfe_string_t *sbdIMEI);
  /**
   * @brief Read the 15 digit satellite (SBD) IMEI (AT+USATSN).
   *
   * @return The 15 digit satellite IMEI. Empty on failure.
   */
  sfe_string_t getSatelliteIMEI(void);         // The 15 digit SBD IMEI. Empty if the read fails
  /**
   * @brief Read the satellite serial number (AT+USATSN).
   *
   * @return The satellite serial number. Empty on failure.
   */
  sfe_string_t getSatelliteSerialNumber(void); // The satellite serial number. Empty if the read fails

  // +USATINFO: satellite system information. Only available in the satellite RAT
  /**
   * @brief Read the satellite system information (AT+USATINFO). Only available in the satellite RAT.
   *
   * @param info Returns the satellite system information.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSatelliteInfo(IRIDIUM_9604_sat_info_t *info);

  // +CIER: indicator event reporting (+CIEV URCs)
  /**
   * @brief Configure the indicator event reporting (AT+CIER): the +CIEV signal quality, service availability and SV / beam coordinate URCs.
   *
   * @param mode IRIDIUM_9604_CIER_MODE_ENABLE to enable the +CIEV URCs.
   * @param signalQuality Enable the signal quality indication (+CIEV:0).
   * @param serviceAvailability Enable the service availability indication (+CIEV:1).
   * @param svBeamCoordinates Enable the SV and beam coordinates indication (+CIEV:3).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setIndicatorEventReporting(IRIDIUM_9604_cier_mode_t mode = IRIDIUM_9604_CIER_MODE_ENABLE,
                                                  bool signalQuality = true, bool serviceAvailability = true,
                                                  bool svBeamCoordinates = false);
  /**
   * @brief Read the indicator event reporting configuration (AT+CIER?).
   *
   * @param mode Returns the mode.
   * @param signalQuality Returns true if the signal quality indication is enabled.
   * @param serviceAvailability Returns true if the service availability indication is enabled.
   * @param svBeamCoordinates Returns true if the SV and beam coordinates indication is enabled.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getIndicatorEventReporting(IRIDIUM_9604_cier_mode_t *mode, bool *signalQuality,
                                                  bool *serviceAvailability, bool *svBeamCoordinates);
  // The most recent satellite signal quality (0-5 bars) and service availability, from the +CIEV URCs.
  // -1 if not yet known. Call bufferedPoll regularly to process the URCs.
  /**
   * @brief The most recent satellite signal quality (0-5 bars), from the +CIEV URCs. Call bufferedPoll() regularly to process the URCs.
   *
   * @return The signal quality (0-5), or -1 if not yet known.
   */
  int getSatelliteSignalQuality(void) { return _satelliteSignalQuality; }
  /**
   * @brief The most recent satellite service availability, from the +CIEV URCs. Call bufferedPoll() regularly to process the URCs.
   *
   * @return 1 if the service is available, 0 if not, or -1 if not yet known.
   */
  int isSatelliteServiceAvailable(void) { return _satelliteServiceAvailable; }
  // Wait (calling bufferedPoll) for the first +CIEV signal quality indication. Returns the signal quality (0-5) or -1 on timeout.
  // Enables the indicator event reporting (setIndicatorEventReporting) if needed.
  /**
   * @brief Wait (calling bufferedPoll()) for the first +CIEV signal quality indication. Enables the indicator event reporting if required.
   *
   * @param timeout The timeout (ms).
   * @return The signal quality (0-5), or -1 on timeout.
   */
  int waitForSatelliteSignalQuality(unsigned long timeout = 60000);
  // +CIEV callbacks
  /**
   * @brief Set the callback for the +CIEV signal quality indication.
   *
   * @param signalQualityCallback The callback: the signal quality (0-5).
   */
  void setSatelliteSignalQualityCallback(void (*signalQualityCallback)(int signalQuality));
  /**
   * @brief Set the callback for the +CIEV service availability indication.
   *
   * @param serviceAvailabilityCallback The callback: true if the service is available.
   */
  void setSatelliteServiceAvailabilityCallback(void (*serviceAvailabilityCallback)(bool serviceAvailable));
  /**
   * @brief Set the callback for the +CIEV SV and beam coordinates indication. Enable it with setIndicatorEventReporting(IRIDIUM_9604_CIER_MODE_ENABLE, false, false, true).
   *
   * @param svBeamCallback The callback: the SV and beam coordinates.
   */
  void setSatelliteSVBeamCallback(void (*svBeamCallback)(IRIDIUM_9604_sv_beam_coords_t coords));

  // +CULK: unlock (unlockKey is 16 hexadecimal digits) and lock status
  /**
   * @brief Unlock the module (AT+CULK).
   *
   * @param unlockKey The unlock key: 16 hexadecimal digits.
   * @param status Returns the lock status (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t unlock(const char *unlockKey, IRIDIUM_9604_lock_status_t *status = nullptr);
  /**
   * @brief Read the lock status (AT+CULK?).
   *
   * @return The lock status. IRIDIUM_9604_LOCK_STATUS_INVALID on failure.
   */
  IRIDIUM_9604_lock_status_t getLockStatus(void);

  // +SBDAREG: automatic registration
  /**
   * @brief Set the SBD automatic registration mode (AT+SBDAREG).
   *
   * @param mode The automatic registration mode.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSBDAutoRegistration(IRIDIUM_9604_sbdareg_mode_t mode);
  /**
   * @brief Read the SBD automatic registration mode (AT+SBDAREG?).
   *
   * @param mode Returns the automatic registration mode.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSBDAutoRegistration(IRIDIUM_9604_sbdareg_mode_t *mode);
  /**
   * @brief Set the callback for the +AREG automatic registration URC.
   *
   * @param autoRegistrationCallback The callback: the +AREG event and the registration error code (see getSBDErrorString()).
   */
  void setSBDAutoRegistrationCallback(void (*autoRegistrationCallback)(IRIDIUM_9604_areg_event_t event, int regError));

  // +SBDD: clear the MO and/or MT buffers
  /**
   * @brief Clear the mobile originated and/or mobile terminated SBD buffers (AT+SBDD).
   *
   * The 9604 needs an equals (AT+SBDD=0) and replies +SBDD:\<result\>. (AT+SBDD0 - the 9602 / 9603 format,
   * and the format in the 9604 AT manual v1.5 BETA - returns "+CME ERROR: unknown".)
   *
   * @param buffers Which buffer(s) to clear.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t clearSBDBuffers(IRIDIUM_9604_sbd_clear_t buffers = IRIDIUM_9604_SBD_CLEAR_MO);

  // +SBDDET: detach. error (if not nullptr) returns the <error> code: 0 or negative - see getSBDErrorString
  /**
   * @brief Detach from the SBD gateway (AT+SBDDET).
   *
   * @param error Returns the +SBDDET error code: 0 or negative - see getSBDErrorString() (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sbdDetach(int *error = nullptr);

  // +SBDDSC: delivery short code (0-255). See IRIDIUM_9604_SBDDSC_HOLD_MT_DELIVERY etc.
  /**
   * @brief Set the SBD delivery short code (AT+SBDDSC). See IRIDIUM_9604_SBDDSC_HOLD_MT_DELIVERY etc.
   *
   * @param dsc The delivery short code (0-255).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSBDDeliveryShortCode(uint8_t dsc);
  /**
   * @brief Read the SBD delivery short code (AT+SBDDSC?).
   *
   * @param dsc Returns the delivery short code.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSBDDeliveryShortCode(uint8_t *dsc);

  // +SBDI: initiate an SBD session (no ring alert support, always detaches)
  /**
   * @brief Initiate an SBD session (AT+SBDI). No ring alert support. Always detaches.
   *
   * @param result Returns the session result.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sbdSession(IRIDIUM_9604_sbd_session_t *result);
  // +SBDIX / +SBDIXA: initiate an extended SBD session (registers for ring alerts)
  // answeringRingAlert: true uses +SBDIXA - use this when the session is in response to a ring alert
  // location: optional "[+|-]DDMM.MMM,[+|-]dddmm.mmm" (the Iridium 9602/9603 format). Not documented for the 9604. nullptr omits it
  /**
   * @brief Initiate an extended SBD session (AT+SBDIX, or AT+SBDIXA when answering a ring alert). This also registers for ring alerts.
   *
   * @param result Returns the session result.
   * @param answeringRingAlert true to use +SBDIXA - when the session is in response to a ring alert.
   * @param location Optional location "[+|-]DDMM.MMM,[+|-]dddmm.mmm" (the Iridium 9602/9603 format - not documented for the 9604). nullptr omits it.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sbdSessionExtended(IRIDIUM_9604_sbd_session_t *result, bool answeringRingAlert = false, const char *location = nullptr);

  // +SBDLOE: traffic management status. status: 0 = time is valid. time: seconds to the end of the traffic management period
  /**
   * @brief Read the SBD traffic management status (AT+SBDLOE).
   *
   * @param status Returns the status: 0 = the time is valid.
   * @param time Returns the time (s) until the end of the traffic management period.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSBDTrafficManagementStatus(int *status, unsigned long *time);

  // +SBDR: read the MT buffer. The data is HEX-decoded. length is the number of bytes read
  /**
   * @brief Read the mobile terminated buffer (AT+SBDR). The library HEX-decodes the data.
   *
   * @param data Where to store the data.
   * @param maxLength The size of the buffer.
   * @param length Returns the number of bytes read.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t readSBDData(uint8_t *data, size_t maxLength, size_t *length);
  // +SBDR: read the MT buffer as NULL-terminated text. maxLength includes the NULL
  /**
   * @brief Read the mobile terminated buffer (AT+SBDR) as NULL-terminated text.
   *
   * @param text Where to store the text.
   * @param maxLength The size of text, including the NULL.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t readSBDText(char *text, size_t maxLength);

  // +SBDST: SBD session timeout in seconds. 0 = infinite (default after power-cycle)
  /**
   * @brief Set the SBD session timeout (AT+SBDST).
   *
   * @param timeout The session timeout (s). 0 = infinite (the default after power-cycle).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setSBDSessionTimeout(int timeout);
  /**
   * @brief Read the SBD session timeout (AT+SBDST?).
   *
   * @param timeout Returns the session timeout (s).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSBDSessionTimeout(int *timeout);

  // +SBDSX: SBD status extended
  /**
   * @brief Read the extended SBD status (AT+SBDSX).
   *
   * @param status Returns the extended SBD status.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getSBDStatusExtended(IRIDIUM_9604_sbd_status_t *status);

  // +SBDW: write the MO buffer. The data is HEX-encoded by the library. status (if not nullptr) returns the <status>: 0 = success
  /**
   * @brief Write binary data to the mobile originated buffer (AT+SBDW). The library HEX-encodes the data.
   *
   * @param data The data. Maximum 340 bytes.
   * @param length The number of bytes.
   * @param status Returns the +SBDW status: 0 = success (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t writeSBDData(const uint8_t *data, size_t length, int *status = nullptr);
  /**
   * @brief Write text to the mobile originated buffer (AT+SBDW). The library HEX-encodes the text.
   *
   * @param text The NULL-terminated text. Maximum 340 bytes.
   * @param status Returns the +SBDW status: 0 = success (optional).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t writeSBDText(const char *text, int *status = nullptr);

  // +SBDREG?: SBD registration status (Additional Commands Beta)
  /**
   * @brief Read the SBD registration status (AT+SBDREG?). From the Iridium 9604 Additional Commands (Beta).
   *
   * @return The registration status. IRIDIUM_9604_SBDREG_INVALID on failure.
   */
  IRIDIUM_9604_sbdreg_status_t getSBDRegistrationStatus(void);

  // +RFSCAN: satellite RF scan (Additional Commands Beta). results must hold IRIDIUM_9604_RFSCAN_NUM_CHANNELS (252) values,
  // in 1/10th dBm. numResults returns the number of values read.
  // WARNING: this enters a test mode. The module must be rebooted (e.g. reset()) to enter normal operation again.
  /**
   * @brief Perform a satellite RF scan (AT+RFSCAN): the RSSI of all 252 channels. From the Iridium 9604 Additional Commands (Beta).
   *
   * @warning This enters a test mode. The module must be rebooted (e.g. reset()) to enter normal operation again.
   *
   * @param results Returns the RSSI results in 1/10th dBm. Must hold IRIDIUM_9604_RFSCAN_NUM_CHANNELS (252) values.
   * @param numResults Returns the number of values read.
   * @param timeout The AT command timeout (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t satelliteRFScan(int16_t *results, int *numResults, unsigned long timeout = IRIDIUM_9604_3_MIN_TIMEOUT);

  // Convert an SBD error code (+SBDIX <MO status>, +SBDDET <error>, +AREG <reg error>) to text. Positive or negative codes are accepted
  /**
   * @brief Convert an SBD error code (+SBDIX MO status, +SBDDET error, +AREG reg error) to text. Positive or negative codes are accepted.
   *
   * @param error The SBD error code.
   * @return The error text.
   */
  static const char *getSBDErrorString(int error);

  // High-level SBD send / receive - similar to the SparkFun IridiumSBD library
  // These write the MO buffer (if txData is not nullptr), start an extended SBD session (+SBDIX), check the result
  // and read the MT message (if one was received and rxBuffer is not nullptr).
  // On return, *rxLength holds the number of bytes received (0 if none). Call getLastSBDSession() for the full session result.
  /**
   * @brief Send a text message using SBD: write the MO buffer (+SBDW), start an extended SBD session (+SBDIX) and check the result. Similar to the SparkFun IridiumSBD library. Sending messages uses credits!
   *
   * @param message The NULL-terminated message text. Maximum 340 bytes.
   * @return IRIDIUM_9604_SUCCESS on success. IRIDIUM_9604_ERROR_SBD_SESSION_FAILED if the session failed: see getLastSBDSession().moStatus and getSBDErrorString().
   */
  IRIDIUM_9604_error_t sendSBDText(const char *message);
  /**
   * @brief Send a binary message using SBD: write the MO buffer (+SBDW), start an extended SBD session (+SBDIX) and check the result. Sending messages uses credits!
   *
   * @param txData The data to send. nullptr = send nothing.
   * @param txLength The number of bytes to send.
   * @return IRIDIUM_9604_SUCCESS on success. IRIDIUM_9604_ERROR_SBD_SESSION_FAILED if the session failed: see getLastSBDSession().moStatus and getSBDErrorString().
   */
  IRIDIUM_9604_error_t sendSBDBinary(const uint8_t *txData, size_t txLength);
  /**
   * @brief Send a text message (or nothing) and receive any waiting MT message using SBD: write the MO buffer (+SBDW), start an extended SBD session (+SBDIX), check the result and read the MT message (+SBDR). Sending messages uses credits!
   *
   * @param message The NULL-terminated message text, or nullptr to send nothing (a mailbox check).
   * @param rxBuffer Where to store the received MT message. nullptr = do not read the MT message.
   * @param rxLength In: the size of rxBuffer. Out: the number of bytes received (0 if none).
   * @return IRIDIUM_9604_SUCCESS on success. IRIDIUM_9604_ERROR_SBD_SESSION_FAILED if the session failed. IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW if the MT message did not fit in rxBuffer.
   */
  IRIDIUM_9604_error_t sendReceiveSBDText(const char *message, uint8_t *rxBuffer, size_t *rxLength);  // rxLength: in = rxBuffer size; out = bytes received
  /**
   * @brief Send a binary message (or nothing) and receive any waiting MT message using SBD: write the MO buffer (+SBDW), start an extended SBD session (+SBDIX), check the result and read the MT message (+SBDR). Sending messages uses credits!
   *
   * @param txData The data to send. nullptr = send nothing.
   * @param txLength The number of bytes to send.
   * @param rxBuffer Where to store the received MT message. nullptr = do not read the MT message.
   * @param rxLength In: the size of rxBuffer. Out: the number of bytes received (0 if none).
   * @return IRIDIUM_9604_SUCCESS on success. IRIDIUM_9604_ERROR_SBD_SESSION_FAILED if the session failed. IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW if the MT message did not fit in rxBuffer.
   */
  IRIDIUM_9604_error_t sendReceiveSBDBinary(const uint8_t *txData, size_t txLength, uint8_t *rxBuffer, size_t *rxLength); // rxLength: in = rxBuffer size; out = bytes received
  // The result of the most recent SBD session (sbdSession, sbdSessionExtended, or the send/receive methods)
  /**
   * @brief The result of the most recent SBD session (sbdSession(), sbdSessionExtended() or the send / receive methods).
   *
   * @return The session result.
   */
  IRIDIUM_9604_sbd_session_t getLastSBDSession(void) { return _lastSBDSession; }
  // The number of MT messages waiting at the gateway, from the most recent SBD session. -1 if unknown
  /**
   * @brief The number of MT messages waiting at the gateway, from the most recent SBD session.
   *
   * @return The number of waiting messages, or -1 if unknown.
   */
  int getWaitingMessageCount(void) { return _lastSBDSession.mtQueued; }
  // Has an SBD ring alert been received? (+SBDSX <RA flag>)
  /**
   * @brief Check if an SBD ring alert has been received (the +SBDSX RA flag).
   *
   * @return true if a ring alert has been received.
   */
  bool hasRingAlert(void);
  // The AT command timeout used for SBD sessions (+SBDI, +SBDIX, +SBDDET). Default 5 minutes.
  // Use setSBDSessionTimeout (+SBDST) to set the module's own session timeout - shorter than this.
  /**
   * @brief Set the AT command timeout used for SBD sessions (+SBDI, +SBDIX, +SBDDET). Default: 5 minutes. Use setSBDSessionTimeout() to set the module's own session timeout - which should be shorter than this.
   *
   * @param timeout_ms The timeout (ms).
   */
  void setSBDATTimeout(unsigned long timeout_ms) { _sbdATTimeout = timeout_ms; }
  /**
   * @brief Read the AT command timeout used for SBD sessions.
   *
   * @return The timeout (ms).
   */
  unsigned long getSBDATTimeout(void) { return _sbdATTimeout; }

  // Non-blocking SBD sessions
  /**
   * @brief Set the SBD session callback - and make the SBD sessions non-blocking.
   *
   * Without a callback (the default), the SBD session methods (sendSBDText, sendSBDBinary, sendReceiveSBDText,
   * sendReceiveSBDBinary, sbdSession, sbdSessionExtended) are blocking: they return when the session is complete,
   * which can take several minutes.
   *
   * With a callback, they are non-blocking: they write the MO buffer (+SBDW), send the session command (AT+SBDIX)
   * and return IRIDIUM_9604_SUCCESS straight away. Call bufferedPoll() regularly (e.g. in loop()). bufferedPoll()
   * watches for the +SBDIX response and calls the callback when the session is complete. The callback is called
   * from bufferedPoll() - after the URCs have been processed - so it can call other library methods
   * (e.g. readSBDData, clearSBDBuffers), or start the next session.
   *
   * While the session is in progress, the module cannot accept AT commands: the other library methods return
   * IRIDIUM_9604_ERROR_SBD_BUSY. Use isSBDSessionInProgress() to check if a session is in progress, and
   * getLastSBDSessionStatus() / getLastSBDSession() for the result of the most recent session.
   * cancelSBDSession() cancels the session. The session is timed out after getSBDATTimeout() (default 5 minutes).
   *
   * sendReceiveSBDText / sendReceiveSBDBinary: if a message was received (MT status 1), it is read (+SBDR) into
   * rxBuffer before the callback is called, and *rxLength is updated. rxBuffer and rxLength must stay valid until
   * the callback is called (e.g. make them global or static).
   *
   * @param sbdCallback The callback, or nullptr to make the SBD sessions blocking again.
   *        status: IRIDIUM_9604_SUCCESS; IRIDIUM_9604_ERROR_SBD_SESSION_FAILED (see session->moStatus and getSBDErrorString());
   *        IRIDIUM_9604_ERROR_SBD_RX_OVERFLOW; IRIDIUM_9604_ERROR_ERROR (ERROR / +CME ERROR - see getLastErrorText());
   *        IRIDIUM_9604_ERROR_TIMEOUT; IRIDIUM_9604_ERROR_SBD_CANCELLED.
   *        session: the +SBDIX result (all six fields), or nullptr if no result was received.
   */
  void setSBDCallback(IRIDIUM_9604_sbd_callback_t sbdCallback) { _sbdCallback = sbdCallback; }
  /**
   * @brief Check if a non-blocking SBD session is in progress (or being cancelled).
   *
   * Becomes false just before the callback is called.
   *
   * @return true if a session is in progress.
   */
  bool isSBDSessionInProgress(void) { return (_sbdState != IRIDIUM_9604_SBD_STATE_IDLE); }
  /**
   * @brief The status of the most recent SBD session - the status passed to the callback.
   *
   * For blocking sessions, the value returned by the session method.
   *
   * @return The status. IRIDIUM_9604_ERROR_INVALID if no session has been started.
   */
  IRIDIUM_9604_error_t getLastSBDSessionStatus(void) { return _lastSBDSessionStatus; }
  /**
   * @brief Cancel the non-blocking SBD session (the equivalent of ISBDCallback returning false in the
   * SparkFun IridiumSBD library).
   *
   * Sends a single CR to the module, to abort AT+SBDIX. (The "Can be aborted" attribute of the satellite commands
   * is not documented in the 9604 AT manual v1.5 BETA: if the module does not abort the session, it ends normally.)
   * The library waits (non-blocking) for the module's final result code - for up to IRIDIUM_9604_SBD_CANCEL_TIMEOUT -
   * then calls the callback with IRIDIUM_9604_ERROR_SBD_CANCELLED. If the +SBDIX result arrives first, it is passed
   * to the callback: the MO message may have been sent!
   *
   * @return IRIDIUM_9604_SUCCESS if the cancellation has started. IRIDIUM_9604_ERROR_INVALID if no session is in progress.
   */
  IRIDIUM_9604_error_t cancelSBDSession(void);

  // ===========================================================================================
  // The URC handler interface - see urcHandler.h. Used by the URC handler classes. Not for general use.
  // ===========================================================================================
  /**
   * @brief urcHandlerInterface: the debug printer, for the URC handlers.
   *
   * @return The debug printer.
   */
  SparkFun_Iridium_9604::SfeDebugPrint &urcDebug(void) { return *this; }
  /**
   * @brief urcHandlerInterface: the protocol of the most recent socket operation on a socket.
   *
   * @param socket The socket number.
   * @return IRIDIUM_9604_TCP, IRIDIUM_9604_UDP or 0.
   */
  int urcGetLastSocketProtocol(int socket);
  /**
   * @brief urcHandlerInterface: read the TCP data indicated by a +UUSORD URC and pass it to the socket read callback(s).
   *
   * @param socket The socket number.
   * @param length The number of bytes indicated by the URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t urcSocketReadIndication(int socket, int length) { return parseSocketReadIndication(socket, length); }
  /**
   * @brief urcHandlerInterface: read the UDP data indicated by a +UUSORF URC and pass it to the socket read callback(s).
   *
   * @param socket The socket number.
   * @param length The number of bytes indicated by the URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t urcSocketReadIndicationUDP(int socket, int length) { return parseSocketReadIndicationUDP(socket, length); }
  /**
   * @brief urcHandlerInterface: record the IP addresses from a +UUSOLI URC (see lastRemoteIP()).
   *
   * @param localIP The local IP address.
   * @param remoteIP The remote IP address.
   */
  void urcSocketListenIndication(sfe_ip_address_t localIP, sfe_ip_address_t remoteIP);
  /**
   * @brief urcHandlerInterface: process one NMEA sentence from a +UUGNMEA URC.
   *
   * @param sentence The NMEA sentence: $ to the checksum, without the CR LF.
   * @param length The sentence length.
   */
  void urcProcessNMEA(const char *sentence, size_t length) { processNMEA(sentence, length); }
  /**
   * @brief urcHandlerInterface: record the latest +CIEV indicator value.
   *
   * @param indicator The indicator.
   * @param value The indicator value.
   */
  void urcIndicatorEvent(int indicator, int value);

  // The registered NMEA messages and URC handlers
  SparkFun_Iridium_9604::nmeaMessageVector nmeaMessages; ///< The NMEA message objects - one per supported NMEA message.
  SparkFun_Iridium_9604::urcHandlerVector urcHandlers; ///< The URC handler objects - one per registered URC handler.

protected:
  SparkFun_Iridium_9604::IridiumDeviceBus *_sfeBus; ///< The UART

  int _powerPin; ///< The PWR_ON pin. -1 if not connected.
  int _resetPin; ///< The RESET_N pin. -1 if not connected.
  bool _invertPowerPin = false; ///< Invert the power pin polarity.
  IRIDIUM_9604_pin_write_callback_t _powerOnPinWriteCallback = nullptr; ///< The PWR_ON pin write callback. nullptr = use _powerPin.
  IRIDIUM_9604_pin_write_callback_t _resetPinWriteCallback = nullptr; ///< The RESET_N pin write callback. nullptr = use _resetPin.

  unsigned long _baud; ///< The current baud rate.
  sfe_ip_address_t _lastRemoteIP; ///< The remote IP address from the most recent +UUSOLI URC.
  sfe_ip_address_t _lastLocalIP; ///< The local IP address from the most recent +UUSOLI URC.
  uint8_t _maxInitTries; ///< The maximum number of initialization attempts.
  bool _autoTimeZoneForBegin = true; ///< Enable the automatic time zone update during begin().
  static const size_t _lastErrorTextSize = 64; ///< The size of _lastErrorText.
  char _lastErrorText[_lastErrorTextSize] = {0}; ///< The \<err\> from the most recent +CME ERROR / +CMS ERROR response.
  size_t _lastErrorTextLength = 0; ///< The number of characters in _lastErrorText.
  int _cmeErrorIndex = 0; ///< extendedErrorCheck: the number of IRIDIUM_9604_RESPONSE_CME_ERROR characters matched.
  int _cmsErrorIndex = 0; ///< extendedErrorCheck: the number of IRIDIUM_9604_RESPONSE_CMS_ERROR characters matched.
  bool _extendedErrorCapturing = false; ///< extendedErrorCheck: true while the \<err\> text is being read.
  bool _bufferedPollReentrant = false; ///< Prevent reentry of bufferedPoll - just in case it gets called from a callback
  bool _pollReentrant = false;         ///< Prevent reentry of poll - just in case it gets called from a callback
  bool _checkCallbacksReentrant = false; ///< Prevent reentry of checkCallbacks

#define _RXBuffSize 2056 ///< The size of the receive buffer and the backlog.
  const unsigned long _rxWindowMillis = 2; ///< 1ms is not quite long enough for a single char at 9600 baud. millis roll over much less often than micros. See notes in .cpp re. ESP32!
  char *_iridiumRXBuffer;                  ///< Allocated in DevIridium9604::begin
  char *_pruneBuffer; ///< A temporary buffer used by pruneBacklog().
  char *_iridiumResponseBacklog; ///< The backlog: data (URCs) received while waiting for an AT command response.
  int _iridiumResponseBacklogLength = 0; ///< The backlog could contain binary data so we can't use strlen to find its length
  // bufferedPoll keeps any incomplete line (no CR LF yet) here, and prepends it next time. New for the 9604 library -
  // a burst of +UUGNMEA URCs can easily be split across two bufferedPoll calls.
#define _partialLineSize 256 ///< The size of the bufferedPoll() partial line buffer.
  char *_partialLine; ///< An incomplete line from bufferedPoll() - processed when the rest of the line arrives.
  int _partialLineLength = 0; ///< The length of _partialLine.

  // The socket read callbacks are shared by the +UUSORD and +UUSORF URCs - so they are stored here, not in the URC handlers
  void (*_socketReadCallback)(int, sfe_string_t); ///< The original socket read callback.
  void (*_socketReadCallbackPlus)(int, const char *, int, sfe_ip_address_t, int); ///< socket, data, length, remoteAddress, remotePort

  int _lastSocketProtocol[IRIDIUM_9604_NUM_SOCKETS]; ///< Record the protocol for each socket to avoid having to call querySocketType in parseSocketReadIndication

  // Satellite
  int _satelliteSignalQuality = -1;    ///< From +CIEV:0
  int _satelliteServiceAvailable = -1; ///< From +CIEV:1
  IRIDIUM_9604_sbd_session_t _lastSBDSession; ///< The result of the most recent SBD session.
  unsigned long _sbdATTimeout = IRIDIUM_9604_SBD_SESSION_DEFAULT_TIMEOUT; ///< The AT command timeout for SBD sessions (ms).

  // Non-blocking SBD sessions
  static const uint8_t IRIDIUM_9604_SBD_STATE_IDLE = 0;        ///< _sbdState: no session in progress
  static const uint8_t IRIDIUM_9604_SBD_STATE_IN_PROGRESS = 1; ///< _sbdState: the session command has been sent. Waiting for the result
  static const uint8_t IRIDIUM_9604_SBD_STATE_CANCELLING = 2;  ///< _sbdState: cancelSBDSession has been called. Waiting for the final result code
  IRIDIUM_9604_sbd_callback_t _sbdCallback = nullptr; ///< The SBD session callback. nullptr = blocking sessions.
  uint8_t _sbdState = IRIDIUM_9604_SBD_STATE_IDLE; ///< The state of the non-blocking SBD session.
  unsigned long _sbdStartTime = 0; ///< millis when the non-blocking session started (or was cancelled).
  bool _sbdExtended = true; ///< true for +SBDIX / +SBDIXA; false for +SBDI.
  bool _sbdHighLevel = false; ///< true if the session was started by sendReceiveSBD: check the MO / MT status and read the MT message.
  bool _sbdHighLevelNext = false; ///< Set by sendReceiveSBD before it starts the session.
  uint8_t *_sbdRxBuffer = nullptr; ///< sendReceiveSBD: where to store the MT message.
  size_t *_sbdRxLength = nullptr; ///< sendReceiveSBD: the size of _sbdRxBuffer in, the number of bytes received out.
  size_t _sbdRxBufferSize = 0; ///< sendReceiveSBD: the size of _sbdRxBuffer.
  bool _sbdComplete = false; ///< The session is complete: call the callback.
  IRIDIUM_9604_error_t _sbdCompleteStatus = IRIDIUM_9604_ERROR_SUCCESS; ///< The status for the callback.
  bool _sbdHaveResult = false; ///< true if the +SBDIX result was received.
  IRIDIUM_9604_error_t _lastSBDSessionStatus = IRIDIUM_9604_ERROR_INVALID; ///< The status of the most recent SBD session.
  /**
   * @brief Send an SBD session command (+SBDI / +SBDIX / +SBDIXA) and parse the result.
   *
   * @param command The AT command, without the "AT".
   * @param responseTag The response prefix, e.g. "+SBDIX:".
   * @param result Returns the session result.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sbdSessionInternal(const char *command, const char *responseTag, IRIDIUM_9604_sbd_session_t *result);
  /**
   * @brief Check the result of an SBD session: the MO status (0 to -4 = success) and the MT status (2 = error). Used by sendReceiveSBD.
   *
   * @param session The session result.
   * @return IRIDIUM_9604_SUCCESS or IRIDIUM_9604_ERROR_SBD_SESSION_FAILED.
   */
  IRIDIUM_9604_error_t checkSBDSessionResult(const IRIDIUM_9604_sbd_session_t &session);
  /**
   * @brief Non-blocking SBD session: check an event (line) from bufferedPoll for the session result, ERROR, +CME ERROR or ABORTED.
   *
   * @param event The event.
   * @return true if the event was the session result / final result code.
   */
  bool processSBDSessionEvent(const char *event);
  /**
   * @brief Non-blocking SBD session: mark the session complete. checkSBDSession calls the callback.
   *
   * @param status The status for the callback.
   */
  void completeSBDSession(IRIDIUM_9604_error_t status);
  /**
   * @brief Non-blocking SBD session: check for a timeout; read the MT message (sendReceiveSBD) and call the callback when the session is complete. Called by bufferedPoll.
   */
  void checkSBDSession(void);
  /**
   * @brief Print the SBD session result (debug).
   *
   * @param session The session result.
   */
  void printSBDSession(const IRIDIUM_9604_sbd_session_t &session);
  /**
   * @brief The common code for the high-level SBD send / receive methods.
   *
   * @param txData The data to send. nullptr = send nothing.
   * @param txLength The number of bytes to send.
   * @param txIsText true if txData is text.
   * @param rxBuffer Where to store the received MT message. nullptr = do not read the MT message.
   * @param rxLength In: the size of rxBuffer. Out: the number of bytes received (0 if none).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendReceiveSBD(const uint8_t *txData, size_t txLength, bool txIsText, uint8_t *rxBuffer, size_t *rxLength);

  /** @brief The initialization types used by init(). */
  typedef enum
  {
    IRIDIUM_9604_INIT_STANDARD,
    IRIDIUM_9604_INIT_AUTOBAUD,
    IRIDIUM_9604_INIT_RESET
  } IRIDIUM_9604_init_type_t;

  /**
   * @brief Initialize the module: autobaud, disable echo, configure the URCs etc. Called by begin().
   *
   * @param baud The baud rate.
   * @param initType The initialization type.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t init(unsigned long baud, IRIDIUM_9604_init_type_t initType = IRIDIUM_9604_INIT_STANDARD);

  /**
   * @brief Pulse the PWR_ON pin briefly to turn the module on.
   */
  void powerOn(void);  // Brief pulse on PWR_ON to turn module back on
  /**
   * @brief Pulse the PWR_ON pin for a long time to perform a graceful shutdown. modulePowerOff() (+CPWROFF) is preferred.
   */
  void powerOff(void); // Long pulse on PWR_ON to do a graceful shutdown. Note modulePowerOff (+CPWROFF) is preferred.

  /**
   * @brief Write the PWR_ON pin: using the callback (if set), else the GPIO pin. Never drives the pin high: true releases it.
   *
   * @param state The level the PWR_ON pin should see: false = low (asserted); true = released.
   */
  void writePowerOnPin(bool state);
  /**
   * @brief Write the RESET_N pin: using the callback (if set), else the GPIO pin. Never drives the pin high: true releases it.
   *
   * @param state The level the RESET_N pin should see: false = low (asserted); true = released.
   */
  void writeResetPin(bool state);
  /**
   * @brief Check if the PWR_ON pin can be written: GPIO pin or callback.
   *
   * @return true if the PWR_ON pin can be written.
   */
  bool havePowerOnPin(void) { return ((_powerOnPinWriteCallback != nullptr) || (_powerPin >= 0)); }
  /**
   * @brief Check if the RESET_N pin can be written: GPIO pin or callback.
   *
   * @return true if the RESET_N pin can be written.
   */
  bool haveResetPin(void) { return ((_resetPinWriteCallback != nullptr) || (_resetPin >= 0)); }

  /**
   * @brief Set the Mobile Network Operator profile (AT+UMNOPROF).
   *
   * @param mno The Mobile Network Operator profile.
   * @param autoReset true to reset the module after changing the profile.
   * @param urcNotification true to enable the +UMNOPROF URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t setMNOprofile(mobile_network_operator_t mno, bool autoReset = false, bool urcNotification = false);
  /**
   * @brief Read the Mobile Network Operator profile (AT+UMNOPROF?).
   *
   * @param mno Returns the Mobile Network Operator profile.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t getMNOprofile(mobile_network_operator_t *mno);

  // Wait for an expected response (don't send a command)
  /**
   * @brief Wait for an expected response (or error) from the module. Any other data (URCs) is added to the backlog.
   *
   * @param expectedResponse The expected response.
   * @param expectedError The expected error response.
   * @param timeout The timeout (ms).
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t waitForResponse(const char *expectedResponse, const char *expectedError, uint16_t timeout);

  // Send command with an expected (potentially partial) response, store entire response
  /**
   * @brief Send an AT command and wait for the expected response. Any other data (URCs) is added to the backlog.
   *
   * @param command The AT command, without the "AT".
   * @param expectedResponse The expected response.
   * @param responseDest Where to store the response. Must be large enough.
   * @param commandTimeout The timeout (ms).
   * @param destSize The size of responseDest. 0 = minimumResponseAllocation.
   * @param at true to prefix the command with "AT".
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t sendCommandWithResponse(const char *command, const char *expectedResponse,
                                               char *responseDest, unsigned long commandTimeout, int destSize = minimumResponseAllocation, bool at = true);

  // Send a command -- prepend AT if at is true
  /**
   * @brief Send an AT command. Processes any waiting serial data (URCs) into the backlog first.
   *
   * @param command The AT command, without the "AT".
   * @param at true to prefix the command with "AT".
   */
  void sendCommand(const char *command, bool at);

  const int _maxSocketRead = 1024; ///< The limit on bytes that can be read in a single read

  /**
   * @brief Read the TCP data indicated by a +UUSORD URC and pass it to the socket read callback(s).
   *
   * @param socket The socket number.
   * @param length The number of bytes indicated by the URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t parseSocketReadIndication(int socket, int length);
  /**
   * @brief Read the UDP data indicated by a +UUSORF URC and pass it to the socket read callback(s).
   *
   * @param socket The socket number.
   * @param length The number of bytes indicated by the URC.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t parseSocketReadIndicationUDP(int socket, int length);
  /**
   * @brief Process a +UUSOLI URC: record the IP addresses and call the socket listen callback.
   *
   * @param listeningSocket The listening socket.
   * @param localIP The local IP address.
   * @param listeningPort The listening port.
   * @param socket The socket number.
   * @param remoteIP The remote IP address.
   * @param port The port.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t parseSocketListenIndication(int listeningSocket, sfe_ip_address_t localIP, unsigned int listeningPort, int socket, sfe_ip_address_t remoteIP, unsigned int port);

  // UART Functions - these use the IridiumDeviceBus
  /**
   * @brief Write a NULL-terminated string to the module, through the communication bus.
   *
   * @param s The NULL-terminated string.
   * @return The number of bytes written.
   */
  size_t hwPrint(const char *s);
  /**
   * @brief Write a buffer to the module, through the communication bus.
   *
   * @param buff The data.
   * @param len The number of bytes.
   * @return The number of bytes written.
   */
  size_t hwWriteData(const char *buff, int len);
  /**
   * @brief Write one byte to the module, through the communication bus.
   *
   * @param c The byte.
   * @return The number of bytes written.
   */
  size_t hwWrite(const char c);
  /**
   * @brief Read all the available serial data into inString.
   *
   * @param inString Where to store the data.
   * @return The number of bytes read.
   */
  int readAvailable(char *inString);
  /**
   * @brief Read one character from the module.
   *
   * @return The character.
   */
  char readChar(void);
  /**
   * @brief The number of bytes available to be read from the module.
   *
   * @return The number of bytes available.
   */
  int hwAvailable(void);
  /**
   * @brief Set the communication bus baud rate.
   *
   * @param baud The baud rate.
   */
  virtual void beginSerial(unsigned long baud);

  /**
   * @brief Find the module's baud rate and change it to desiredBaud.
   *
   * @param desiredBaud The desired baud rate.
   * @return IRIDIUM_9604_SUCCESS on success, or an IRIDIUM_9604_error_t error code.
   */
  IRIDIUM_9604_error_t autobaud(unsigned long desiredBaud);

  /**
   * @brief Reset the +CME ERROR / +CMS ERROR matching and clear _lastErrorText. Called before each command.
   */
  void extendedErrorReset(void);
  /**
   * @brief Look for a "+CME ERROR: <err>" or "+CMS ERROR: <err>" response, one character at a time.
   *
   * Saves the \<err\> text in _lastErrorText.
   *
   * @param c The next character from the module.
   * @return true when a complete +CME ERROR / +CMS ERROR line has been received.
   */
  bool extendedErrorCheck(char c);
  /**
   * @brief Allocate a zeroed char buffer (with calloc). Free it with free().
   *
   * @param num The number of chars.
   * @return The buffer, or nullptr if the allocation failed.
   */
  char *iridium_calloc_char(size_t num);

  /**
   * @brief Pass one event (line) to the registered URC handlers.
   *
   * @param event The event: one line, with the CR LF removed.
   * @return true if a handler decoded the event.
   */
  bool processURCEvent(const char *event);
  /**
   * @brief Remove everything except the URCs from the backlog.
   */
  void pruneBacklog(void);
  /**
   * @brief Add one character to the backlog. NULLs are converted to ASCII '0'.
   *
   * @param c The character.
   */
  void addToBacklog(char c);         // Add one character to the backlog (NULLs are converted to ASCII '0')
  /**
   * @brief Move any incomplete bufferedPoll() line into the backlog - so it is processed with the next data.
   */
  void flushPartialLineToBacklog(void); // Move any incomplete bufferedPoll line into the backlog
};
