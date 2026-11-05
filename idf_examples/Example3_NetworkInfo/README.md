# Example3_NetworkInfo

ESP-IDF version of the Arduino example [Example3_NetworkInfo.ino](../../examples/Example3_NetworkInfo/Example3_NetworkInfo.ino).

This example sets the MNO profile and prints the RSSI, the network registration status and the PDP contexts.
This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate and GPIO pins; set the Mobile Network Operator profile
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
