# GNSS_Example1_UBXMONVER

ESP-IDF version of the Arduino example [GNSS_Example1_UBXMONVER.ino](../../examples/GNSS_Example1_UBXMONVER/GNSS_Example1_UBXMONVER.ino).

This example polls the GNSS version information (UBX-MON-VER) with AT+UGUBX, and prints the software and hardware
versions and the extension strings (firmware version, protocol version, GNSS systems).
It works in either RAT: it does not change the RAT.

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
