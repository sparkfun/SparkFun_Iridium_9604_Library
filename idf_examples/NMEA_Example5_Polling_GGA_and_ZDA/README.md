# NMEA_Example5_Polling_GGA_and_ZDA

ESP-IDF version of the Arduino example [NMEA_Example5_Polling_GGA_and_ZDA.ino](../../examples/NMEA_Example5_Polling_GGA_and_ZDA/NMEA_Example5_Polling_GGA_and_ZDA.ino).

This example stores the GGA and ZDA messages in the module memory (AT+UGNMEA="xxx",1,1) and polls them
with getNMEA (AT+UGNMEA?) once per second.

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
