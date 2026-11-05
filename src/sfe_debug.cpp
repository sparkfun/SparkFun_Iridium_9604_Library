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
 * @file sfe_debug.cpp
 *
 * Definitions for SparkFun_Iridium_9604::SfeDebugPrint - see sfe_debug.h.
 * Based on sfe_debug.cpp from the SparkFun u-blox GNSS v4 library.
 */

#include "sfe_debug.h"

namespace SparkFun_Iridium_9604
{

// Print only if debugging is enabled - and, if limited debugging is enabled, only if the message is important
#define SFE_DEBUG_ALLOWED(important) ((_printDebug == true) && (!(_printLimitedDebug && !(important)))) ///< Check whether a debug message is allowed.

  void SfeDebugPrint::debugPrint(const char *message, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(message);
  }
  void SfeDebugPrint::debugPrint(int value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value);
  }
  void SfeDebugPrint::debugPrint(int value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value, printBase);
  }
  void SfeDebugPrint::debugPrint(unsigned int value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value);
  }
  void SfeDebugPrint::debugPrint(unsigned int value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value, printBase);
  }
  void SfeDebugPrint::debugPrint(long value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value);
  }
  void SfeDebugPrint::debugPrint(long value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value, printBase);
  }
  void SfeDebugPrint::debugPrint(unsigned long value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value);
  }
  void SfeDebugPrint::debugPrint(unsigned long value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value, printBase);
  }
  void SfeDebugPrint::debugPrintDouble(double value, int decimalPlaces, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.print(value, decimalPlaces);
  }

  void SfeDebugPrint::debugPrintln(const char *message, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.println(message);
  }
  void SfeDebugPrint::debugPrintln(int value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(int value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value, printBase);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(unsigned int value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(unsigned int value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value, printBase);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(long value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(long value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value, printBase);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(unsigned long value, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(unsigned long value, int printBase, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
    {
      _debugSerial.print(value, printBase);
      _debugSerial.println();
    }
  }
  void SfeDebugPrint::debugPrintln(void)
  {
    if (SFE_DEBUG_ALLOWED(false))
      _debugSerial.println();
  }

  void SfeDebugPrint::debugWrite(char c, bool important)
  {
    if (SFE_DEBUG_ALLOWED(important))
      _debugSerial.write((uint8_t)c);
  }

  void SfeDebugPrint::atDebugPrint(const char *message)
  {
    if ((_printAtDebug == true) && (message != nullptr))
      _debugAtSerial.print(message);
  }
  void SfeDebugPrint::atDebugWrite(const char *buffer, size_t length)
  {
    if ((_printAtDebug == true) && (buffer != nullptr) && (length > 0))
      _debugAtSerial.write((const uint8_t *)buffer, length);
  }
  void SfeDebugPrint::atDebugWrite(char c)
  {
    if (_printAtDebug == true)
      _debugAtSerial.write((uint8_t)c);
  }

#undef SFE_DEBUG_ALLOWED

} // namespace SparkFun_Iridium_9604
