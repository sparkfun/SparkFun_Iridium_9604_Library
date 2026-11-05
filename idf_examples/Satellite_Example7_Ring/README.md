# Satellite_Example7_Ring

ESP-IDF version of the Arduino example [Satellite_Example7_Ring.ino](../../examples/Satellite_Example7_Ring/Satellite_Example7_Ring.ino).

This example waits for an SBD ring alert and then reads the incoming message.
Based on the SparkFun IridiumSBD I2C Arduino Library example Example9_Ring.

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
