# Example2_Identification

ESP-IDF version of the Arduino example [Example2_Identification.ino](../../examples/Example2_Identification/Example2_Identification.ino).

This example prints the module's identification: manufacturer, model, firmware version, serial number,
cellular IMEI, satellite serial number and IMEI, IMSI, SIM CCID, subscriber number, capabilities, the SIM
state and the selected RAT.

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
