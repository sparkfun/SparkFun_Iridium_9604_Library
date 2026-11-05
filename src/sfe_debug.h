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
 * @file sfe_debug.h
 *
 * SfeDebugPrint: the debugPrint() / debugPrintln() helpers, in their own small base class so that
 * other classes (DevIridium9604, nmeaMessageVector, urcHandlerVector) can all inherit real, working
 * debug-print support.
 *
 * Based on sfe_debug.h from the SparkFun u-blox GNSS v4 library. Extended for the Iridium library:
 *  - integer overloads for int / unsigned int / long / unsigned long (the original SARA-R5 library
 *    printed signed values, enums and sizes in its diagnostics)
 *  - debugWrite() for raw characters
 *  - the "AT debug" stream (enableAtDebugging) which echoes the raw AT traffic
 *
 * As in GNSS v4, each inheriting object has its own copy of the debug state. copyDebugStateFrom()
 * lets DevIridium9604::enableDebugging() push its state onto its member nmeaMessages / urcHandlers
 * objects, so they stay in sync per-instance without any shared/static state.
 */

#pragma once

#include "sfe_platform.h"
#include "sfe_bus.h"

namespace SparkFun_Iridium_9604
{

  /** @brief Debug printing: replaces the SARA-R5 library _debugPort prints. A base class of DevIridium9604 and the URC / NMEA classes. */
  class SfeDebugPrint
  {
  public:
    /** @brief Print a debug message (no trailing newline), if debugging is enabled. */
    void debugPrint(const char *message, bool important = false);
    /** @brief Print a signed debug value in decimal, if debugging is enabled. */
    void debugPrint(int value, bool important = false);
    /** @brief Print a signed debug value in a given base (e.g. HEX, DEC), if debugging is enabled. */
    void debugPrint(int value, int printBase, bool important = false);
    /** @brief Print an unsigned debug value in decimal, if debugging is enabled. */
    void debugPrint(unsigned int value, bool important = false);
    /** @brief Print an unsigned debug value in a given base (e.g. HEX, DEC), if debugging is enabled. */
    void debugPrint(unsigned int value, int printBase, bool important = false);
    /** @brief Print a signed (long) debug value in decimal, if debugging is enabled. */
    void debugPrint(long value, bool important = false);
    /** @brief Print a signed (long) debug value in a given base, if debugging is enabled. */
    void debugPrint(long value, int printBase, bool important = false);
    /** @brief Print an unsigned (long) debug value in decimal, if debugging is enabled. */
    void debugPrint(unsigned long value, bool important = false);
    /** @brief Print an unsigned (long) debug value in a given base, if debugging is enabled. */
    void debugPrint(unsigned long value, int printBase, bool important = false);
    /** @brief Print a floating point debug value with the given number of decimal places, if debugging is enabled. */
    void debugPrintDouble(double value, int decimalPlaces, bool important = false);

    /** @brief Print a debug message followed by a newline, if debugging is enabled. */
    void debugPrintln(const char *message, bool important = false);
    /** @brief Print a signed debug value in decimal followed by a newline, if debugging is enabled. */
    void debugPrintln(int value, bool important = false);
    /** @brief Print a signed debug value in a given base followed by a newline, if debugging is enabled. */
    void debugPrintln(int value, int printBase, bool important = false);
    /** @brief Print an unsigned debug value in decimal followed by a newline, if debugging is enabled. */
    void debugPrintln(unsigned int value, bool important = false);
    /** @brief Print an unsigned debug value in a given base followed by a newline, if debugging is enabled. */
    void debugPrintln(unsigned int value, int printBase, bool important = false);
    /** @brief Print a signed (long) debug value in decimal followed by a newline, if debugging is enabled. */
    void debugPrintln(long value, bool important = false);
    /** @brief Print a signed (long) debug value in a given base followed by a newline, if debugging is enabled. */
    void debugPrintln(long value, int printBase, bool important = false);
    /** @brief Print an unsigned (long) debug value in decimal followed by a newline, if debugging is enabled. */
    void debugPrintln(unsigned long value, bool important = false);
    /** @brief Print an unsigned (long) debug value in a given base followed by a newline, if debugging is enabled. */
    void debugPrintln(unsigned long value, int printBase, bool important = false);
    /** @brief Print a blank debug line, if debugging is enabled and not in limited-debug mode. */
    void debugPrintln(void);

    /** @brief Write a single raw character to the debug port, if debugging is enabled. */
    void debugWrite(char c, bool important = false);

    /** @brief Echo raw AT traffic to the AT debug port, if AT debugging is enabled (enableAtDebugging). */
    void atDebugPrint(const char *message);
    /** @brief Echo raw AT traffic (binary-safe) to the AT debug port, if AT debugging is enabled. */
    void atDebugWrite(const char *buffer, size_t length);
    /** @brief Echo one raw AT character to the AT debug port, if AT debugging is enabled. */
    void atDebugWrite(char c);

    /** @brief true if debug messages are enabled. */
    bool debugEnabled(void) const { return _printDebug; }
    /** @brief true if AT-traffic debug messages are enabled. */
    bool atDebugEnabled(void) const { return _printAtDebug; }

    /**
     * @brief Copy debug state (output streams and enabled flags) from another SfeDebugPrint.
     *
     * Lets DevIridium9604::enableDebugging()/disableDebugging() push its own state onto its
     * separately-inherited member objects (nmeaMessages, urcHandlers) right after updating it.
     *
     * @param other The SfeDebugPrint object whose debug state to copy.
     */
    void copyDebugStateFrom(const SfeDebugPrint &other)
    {
      _debugSerial = other._debugSerial;
      _printDebug = other._printDebug;
      _printLimitedDebug = other._printLimitedDebug;
      _debugAtSerial = other._debugAtSerial;
      _printAtDebug = other._printAtDebug;
    }

  protected:
    SfePrint _debugSerial;           ///< The stream to send debug messages to if enabled
    bool _printDebug = false;        ///< Flag to print the debug messages
    bool _printLimitedDebug = false; ///< Flag to print limited (important only) debug messages
    SfePrint _debugAtSerial;         ///< The stream to echo the AT traffic to if enabled
    bool _printAtDebug = false;      ///< Flag to echo the AT traffic
  };

} // namespace SparkFun_Iridium_9604
