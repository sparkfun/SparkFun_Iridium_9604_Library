# Satellite_Example9_PassThru

ESP-IDF version of the Arduino example [Satellite_Example9_PassThru.ino](../../examples/Satellite_Example9_PassThru/Satellite_Example9_PassThru.ino).

This example passes characters between the console and the module, so you can type AT commands directly.
Based on the SparkFun IridiumSBD I2C Arduino Library example Example11_PassThru.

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
