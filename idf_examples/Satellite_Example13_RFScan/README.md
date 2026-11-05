# Satellite_Example13_RFScan

ESP-IDF version of the Arduino example [Satellite_Example13_RFScan.ino](../../examples/Satellite_Example13_RFScan/Satellite_Example13_RFScan.ino).

This example performs a satellite RF scan (AT+RFSCAN) and prints the RSSI of all 252 channels.
AT+RFSCAN enters a test mode. The module is reset afterwards.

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
