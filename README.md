# Introduction
UDP-UART bridge is an embedded app that runs in an ESP32 and allow clients to
send/receive comms (TM/TC) to/from `rovertito` app. Clients can be any computer
in the same subnet that send/receive UDP packets to the ESP32 over Wi-Fi.
The comms between ESP32 and the MCU of `rovertito` use UART.
