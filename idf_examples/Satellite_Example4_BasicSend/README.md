# Satellite_Example4_BasicSend

ESP-IDF version of the Arduino example [Satellite_Example4_BasicSend.ino](../../examples/Satellite_Example4_BasicSend/Satellite_Example4_BasicSend.ino).

This example sends the text message "Hello, world!" using SBD. Sending messages uses credits!
The SBD session is non-blocking (setSBDCallback): bufferedPoll calls the callback when the session is complete.
Press any key to cancel the session (cancelSBDSession).
Based on the SparkFun IridiumSBD I2C Arduino Library example Example3_BasicSend.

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
