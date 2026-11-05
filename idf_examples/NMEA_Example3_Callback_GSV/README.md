# NMEA_Example3_Callback_GSV

ESP-IDF version of the Arduino example [NMEA_Example3_Callback_GSV.ino](../../examples/NMEA_Example3_Callback_GSV/NMEA_Example3_Callback_GSV.ino).

This example shows how to enable the GNSS GSV messages as +UUGNMEA URCs and print the satellite
information with a callback - using the block field accessor. Based on the SparkFun u-blox GNSS v4 library
CallbackExample7_NMEA_GSV.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate and GPIO pins
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
