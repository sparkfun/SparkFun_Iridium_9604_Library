# NMEA_Example4_Callback_All_Messages

ESP-IDF version of the Arduino example [NMEA_Example4_Callback_All_Messages.ino](../../examples/NMEA_Example4_Callback_All_Messages/NMEA_Example4_Callback_All_Messages.ino).

This example enables all 13 NMEA messages supported by AT+UGNMEA (DTM, GBS, GGA, GLL, GNS, GRS, GSA, GST,
GSV, RMC, VLW, VTG and ZDA) as +UUGNMEA URCs and prints some of the fields of each with one callback.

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
