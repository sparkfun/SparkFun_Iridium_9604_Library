# Example7_ConfigurePacketSwitchedData

ESP-IDF version of the Arduino example [Example7_ConfigurePacketSwitchedData.ino](../../examples/Example7_ConfigurePacketSwitchedData/Example7_ConfigurePacketSwitchedData.ino).

This example configures and activates a packet switched data (PSD) profile and prints the IP address.
Note: +UPSD / +UPSDA are not documented for the 9604.
This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.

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
