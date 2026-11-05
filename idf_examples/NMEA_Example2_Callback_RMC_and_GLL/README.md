# NMEA_Example2_Callback_RMC_and_GLL

ESP-IDF version of the Arduino example [NMEA_Example2_Callback_RMC_and_GLL.ino](../../examples/NMEA_Example2_Callback_RMC_and_GLL/NMEA_Example2_Callback_RMC_and_GLL.ino).

This example shows how to enable the GNSS RMC and GLL messages as +UUGNMEA URCs and process them with a
single callback. Based on the SparkFun u-blox GNSS v4 library NMEA callback examples.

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
