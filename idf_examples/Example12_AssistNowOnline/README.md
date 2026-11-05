# Example12_AssistNowOnline

ESP-IDF version of the Arduino example [Example12_AssistNowOnline.ino](../../examples/Example12_AssistNowOnline/Example12_AssistNowOnline.ino).

This example downloads AssistNow Online data via HTTP (using the Iridium 9604 LTE-M connection) and
pushes it to an external u-blox GNSS module connected via I2C - using the SparkFun u-blox GNSS v4 library.
This example uses LTE Cat M1. It selects the LTE Cat M1 RAT (setRAT) if required.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON
* An external u-blox GNSS module (e.g. ZED-F9P, MAX-M10S) connected via I2C (Qwiic)

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate and GPIO pins; set your AssistNow token and the I2C pins
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
