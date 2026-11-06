# Satellite_Example3_GetTime

ESP-IDF version of the Arduino example [Satellite_Example3_GetTime.ino](../../examples/Satellite_Example3_GetTime/Satellite_Example3_GetTime.ino).

The Iridium 9604 does not support AT-MSSTM. This example reads the time from the GNSS (NMEA ZDA) instead,
sets the module clock from the GNSS (AT+UGTMR) and prints it (AT+CCLK).
Based on the SparkFun IridiumSBD I2C Arduino Library example Example4_GetTime.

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
