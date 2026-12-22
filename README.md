# Project Cairn: a mesh network project

Copyright (c) 2026 Beatrice Cesonyte

A work-in-progress mesh network, used to help with communication and location tracking, without the need of an internet connection, let alone electricity.

The main firmware targets the **TTGO LoRa32 v1.6.1 by LILYGO**. Recovered **DXSmart DX-PJ26 + DX-LR30 (STM32/SX1262)** transmit/receive examples are now in [firmware/samples/sx1262_working](firmware/samples/sx1262_working/README.md). These preserve the plain-text tests used for DXSmart and TTGO interoperability; their default radio settings differ from the main TTGO sketches.

The [structured DXSmart receiver experiment](firmware/samples/test_rx/test_rx.ino) is also included, with corrected RadioLib initialisation and bounded packet reads. Its current changes have not been retested on hardware. See the [sample documentation](firmware/samples/sx1262_working/README.md) for settings, build targets, and the recovered STM32CubeProgrammer upload procedure.

**Note 2:** Gateway node was designed to work with RPi 4B for easy traffic routing. I decided on this as I would implement a webserver at some point to be able to use smartphones as nodes. So this is just making life easier :D

> When using Arduino IDE to flash files, be sure the following setings are set exactly as shown:
> <img width="379" height="161" alt="Screenshot 2026-06-09 at 22 20 58" src="https://github.com/user-attachments/assets/42bf90d3-cc4f-4d33-abf4-384b5b4d4909" />

> When compiling and uploading with ```arduino-cli```, ensure you install the board library for esp32, and then use the following commands to FIRST compile, THEN upload:
> ```
> arduino-cli compile  --fqbn esp32:esp32:ttgo-lora32 gateway
> ```
> ```
> arduino-cli upload -p /dev/tty[ACM/USB]X --fqbn esp32:esp32:ttgo-lora32 gateway
> ```
> [ACM/USB] means that you adjust based on your serial port, X represents the number. An example would be: ```ttyUSB0```.
