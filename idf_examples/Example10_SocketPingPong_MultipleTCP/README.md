# Example10_SocketPingPong_MultipleTCP

ESP-IDF version of the Arduino example [Example10_SocketPingPong_MultipleTCP.ino](../../examples/Example10_SocketPingPong_MultipleTCP/Example10_SocketPingPong_MultipleTCP.ino).

This example demonstrates how to transfer data from one Iridium 9604 (or SARA-R5) to another using multiple TCP sockets.
Choose Ping or Pong, and enter the remote IP address, on the console.
This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate and GPIO pins; set the port
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
