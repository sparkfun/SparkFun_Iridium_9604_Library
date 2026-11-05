# Satellite_Example2_CheckSignalQuality

ESP-IDF version of the Arduino example [Satellite_Example2_CheckSignalQuality.ino](../../examples/Satellite_Example2_CheckSignalQuality/Satellite_Example2_CheckSignalQuality.ino).

This example enables the +CIEV indicator events (AT+CIER) and prints the satellite signal quality and
service availability, plus the SBD registration status (AT+SBDREG?).
Based on the SparkFun IridiumSBD I2C Arduino Library example Example1_GettingStarted / Example4_GetTime.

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
