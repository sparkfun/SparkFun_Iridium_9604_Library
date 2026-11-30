# Example14_AssistNowOffline

ESP-IDF version of the Arduino example [Example14_AssistNowOffline.ino](../../examples/Example14_AssistNowOffline/Example14_AssistNowOffline.ino).

This example uses the AssistNow Offline service built-in to the Iridium 9604: it sets the clock using NTP, the module
downloads the AssistNow Offline file over LTE-M (AT+UGAOS=2) and loads the data into its internal u-blox M10 GNSS
(AT+UGPS=1,2,...). The example prints the Time To First Fix. Set `useAssistNow` to `false` to compare.
For privacy, the position is not printed.

## Hardware

* An ESP32 (or other ESP-IDF target) connected to the Iridium 9604 via a UART
* Connect: ESP32 TX to 9604 RXD; ESP32 RX to 9604 TXD; GND to GND
* Optionally connect RTS / CTS (hardware flow control) and PWR_ON

## Building

```
idf.py set-target esp32
idf.py menuconfig      # "Example Configuration": UART port, baud rate, GPIO pins and your AssistNow token
idf.py -p PORT flash monitor
```

`main/idf_component.yml` points at the library in this repository (`override_path: "../../../"`).
