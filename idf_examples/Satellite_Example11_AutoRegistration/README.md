# Satellite_Example11_AutoRegistration

ESP-IDF version of the Arduino example [Satellite_Example11_AutoRegistration.ino](../../examples/Satellite_Example11_AutoRegistration/Satellite_Example11_AutoRegistration.ino).

This example enables SBD automatic registration with reports (AT+SBDAREG=3) and prints the +AREG events.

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
