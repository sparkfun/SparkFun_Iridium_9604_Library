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
 * @file sfe_platform.h
 *
 * Platform portability layer.
 *
 * Based on sfe_platform.h from the SparkFun u-blox GNSS v4 library. This library builds both as an
 * Arduino Library and as an Espressif ESP-IDF Component. Everything that is platform-specific - apart
 * from the UART bus class in sfe_bus.h / sfe_bus.cpp (Arduino) and sfe_bus_esp_idf.h /
 * sfe_bus_esp_idf.cpp (ESP-IDF) - lives here:
 *
 *   sfe_millis()              milliseconds since boot (wraps like Arduino millis())
 *   sfe_micros()              microseconds since boot (wraps like Arduino micros())
 *   sfe_delay(ms)             delay / yield to the RTOS
 *   sfe_yield()               yield to the RTOS / other tasks (Arduino yield())
 *   sfe_pin_output(pin)       configure a GPIO as an output
 *   sfe_pin_input(pin)        configure a GPIO as a (high-impedance) input
 *   sfe_pin_write(pin, high)  drive a GPIO high or low
 *   sfe_string_t              the string type used by the library API
 *                             (Arduino String, or std::string on ESP-IDF)
 *   sfe_string_from_double()  format a double with a given number of decimal places
 *   DEC / HEX                 number bases for debugPrint()
 *
 * Unlike the GNSS v4 library, everything here is inside namespace SparkFun_Iridium_9604. That allows
 * this library and the SparkFun u-blox GNSS v4 library (which has its own, global, sfe_platform.h
 * helpers) to be used together in the same application - see the AssistNow and NTRIP examples.
 *
 * The platform is selected automatically:
 *   ARDUINO defined           -> Arduino (this includes arduino-esp32 used as an ESP-IDF component)
 *   ESP_PLATFORM defined      -> native ESP-IDF
 */

#pragma once

#if defined(ARDUINO)

// ---------------------------------------------------------------------------------------------
// Arduino
// ---------------------------------------------------------------------------------------------

#define SFE_IRIDIUM_ARDUINO 1

#include <Arduino.h>

namespace SparkFun_Iridium_9604
{
  typedef String sfe_string_t;

  static inline unsigned long sfe_millis(void) { return millis(); }
  static inline unsigned long sfe_micros(void) { return micros(); }
  static inline void sfe_delay(unsigned long ms) { delay(ms); }
  static inline void sfe_yield(void) { yield(); }
  static inline void sfe_pin_output(int pin) { pinMode(pin, OUTPUT); }
  static inline void sfe_pin_input(int pin) { pinMode(pin, INPUT); }
  static inline void sfe_pin_write(int pin, bool high) { digitalWrite(pin, high ? HIGH : LOW); }
  static inline void sfe_string_from_double(sfe_string_t &str, double value, int decimalPlaces)
  {
    str = String(value, decimalPlaces); // Pass int: the second parameter type differs between cores (unsigned int on ESP32, unsigned char on AVR)
  }
} // namespace SparkFun_Iridium_9604

#elif defined(ESP_PLATFORM)

// ---------------------------------------------------------------------------------------------
// Native ESP-IDF
// ---------------------------------------------------------------------------------------------

#define SFE_IRIDIUM_ESP_IDF 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "driver/gpio.h"

#ifndef DEC
#define DEC 10
#endif
#ifndef HEX
#define HEX 16
#endif

namespace SparkFun_Iridium_9604
{
  typedef std::string sfe_string_t;

  static inline unsigned long sfe_millis(void) { return (unsigned long)(esp_timer_get_time() / 1000ULL); }
  static inline unsigned long sfe_micros(void) { return (unsigned long)esp_timer_get_time(); }

  // sfe_delay: the library uses short delays inside its polling loops to "allow an RTOS to get an elbow in".
  // With the ESP-IDF default FreeRTOS tick of 100Hz, pdMS_TO_TICKS(1) is zero - and vTaskDelay(0) only
  // yields to tasks of equal priority. So: delays shorter than one tick are done as a short busy-wait
  // followed by a yield; longer delays use vTaskDelay. Setting CONFIG_FREERTOS_HZ=1000 (recommended - see
  // the examples' sdkconfig.defaults) makes every delay a true sleep.
  static inline void sfe_delay(unsigned long ms)
  {
    if (ms == 0)
    {
      taskYIELD();
      return;
    }
    TickType_t ticks = pdMS_TO_TICKS(ms);
    if (ticks == 0)
    {
      esp_rom_delay_us((uint32_t)(ms * 1000UL));
      taskYIELD();
    }
    else
    {
      vTaskDelay(ticks);
    }
  }

  // sfe_yield: Arduino yield() equivalent. Called from inside the library's busy-wait loops.
  // vTaskDelay(1) lets the IDLE task run (feeding the task watchdog) - taskYIELD() alone would not.
  // The loops which call this are waiting for UART data: at 115200 baud the UART RX FIFO / driver
  // ring buffer holds the data while we sleep, so nothing is lost.
  static inline void sfe_yield(void)
  {
    vTaskDelay(1);
  }

  // gpio_config() also selects the GPIO function for the pad (like Arduino pinMode does).
  // The output level should be set with sfe_pin_write() before calling sfe_pin_output(), so the pin
  // does not glitch - the library always does this.
  static inline void sfe_pin_output(int pin)
  {
    gpio_config_t conf = {};
    conf.pin_bit_mask = 1ULL << pin;
    conf.mode = GPIO_MODE_OUTPUT;
    conf.pull_up_en = GPIO_PULLUP_DISABLE;
    conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    conf.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&conf);
  }
  // A high-impedance input - the library relies on the Iridium 9604's internal pull-ups on PWR_ON and RESET_N
  static inline void sfe_pin_input(int pin)
  {
    gpio_config_t conf = {};
    conf.pin_bit_mask = 1ULL << pin;
    conf.mode = GPIO_MODE_INPUT;
    conf.pull_up_en = GPIO_PULLUP_DISABLE;
    conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    conf.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&conf);
  }
  static inline void sfe_pin_write(int pin, bool high) { gpio_set_level((gpio_num_t)pin, high ? 1 : 0); }

  static inline void sfe_string_from_double(sfe_string_t &str, double value, int decimalPlaces)
  {
    char buf[40];
    snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value);
    str = buf;
  }
} // namespace SparkFun_Iridium_9604

#else

#error "SparkFun Iridium 9604: unsupported platform. Arduino (ARDUINO) or ESP-IDF (ESP_PLATFORM) is required."

#endif
