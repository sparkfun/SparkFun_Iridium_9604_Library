# Satellite_Example10_LoopBack

ESP-IDF version of the Arduino example [Satellite_Example10_LoopBack.ino](../../examples/Satellite_Example10_LoopBack/Satellite_Example10_LoopBack.ino).

This example sends the text you type to another RockBLOCK (using the RockBLOCK "RB" + serial number prefix)
and prints any messages received. Sending messages uses credits!
Based on the SparkFun IridiumSBD I2C Arduino Library example Example13_LoopBack.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate and GPIO pins; set the destination RockBLOCK serial number
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
