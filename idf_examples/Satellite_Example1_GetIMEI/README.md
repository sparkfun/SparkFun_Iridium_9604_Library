# Satellite_Example1_GetIMEI

ESP-IDF version of the Arduino example [Satellite_Example1_GetIMEI.ino](../../examples/Satellite_Example1_GetIMEI/Satellite_Example1_GetIMEI.ino).

This example prints the satellite serial number and IMEI (AT+USATSN), the cellular IMEI, the selected RAT,
the satellite system information (AT+USATINFO) and the SBD lock status (AT+CULK?).
Based on the SparkFun IridiumSBD I2C Arduino Library example Example2_GetIMEI.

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
