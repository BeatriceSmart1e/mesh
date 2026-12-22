# DXSmart SX1262 hardware baseline

These are the recovered DX-PJ26 + DX-LR30 plain-text examples previously used for successful DXSmart/TTGO radio tests. The original `tx.cpp` and `rx.cpp` are preserved as separate Arduino sketches, with only filenames and final newlines changed. Each sketch must be compiled and flashed separately.

| Sketch | Purpose |
| --- | --- |
| [tx/tx.ino](tx/tx.ino) | Sends numbered text messages every three seconds. |
| [rx/rx.ino](rx/rx.ino) | Receives text or prints nonprintable data in hexadecimal; reports RSSI/SNR and accepts serial configuration commands. |
| [../test_rx/test_rx.ino](../test_rx/test_rx.ino) | Separate 70-byte Cairn packet receiver experiment, with corrected initialisation and received-length/text bounds. These changes have not been hardware-tested. |

The plain-text samples preserve bring-up behaviour, including disabled CRC and serial debug output. They are diagnostic examples. Their successful historical radio tests do not establish mesh forwarding or destination-confirmed delivery.

## Hardware and build target

Recovered build metadata and upload notes select `STMicroelectronics:stm32:GenF1:pnum=BLACKPILL_F103C8`. One older document labels the MCU differently; confirm the chip marking before flashing another board. The samples rely on the selected board variant's default SPI pins.

| SX1262 signal | STM32 pin |
| --- | --- |
| NSS | PA4 |
| DIO1 | PC15 |
| Reset | PA3 |
| Busy | PA2 |

All three STM32 sketches use a 115200-baud serial console. The installed build environment used for recovery is Arduino CLI 1.5.1, STM32 core 2.12.0, and RadioLib 7.7.1. Recovery did not include hardware testing.

## Radio settings

| Setting | Recovered TX/RX defaults | RX `preset p2p` | Structured receiver experiment |
| --- | --- | --- | --- |
| Frequency | 868.1 MHz | 868.0 MHz | 868.0 MHz |
| Bandwidth | 125 kHz | 125 kHz | 125 kHz |
| Spreading factor | 7 | 7 | 7 |
| Coding rate | 4/5 | 4/5 | 4/5 |
| Sync word | `0x34` | `0x12` | `0x12` |
| Configured power | 10 dBm | 10 dBm | 10 dBm |
| Preamble | 8 symbols | 8 symbols | 8 symbols |
| TCXO control | 1.6 V | 1.6 V | 1.6 V |
| LDO-only mode | Disabled | Disabled | Disabled |
| Payload CRC | Disabled | Disabled | Disabled |

The recovered receiver's preset named `lorawan` restores the default column; it selects radio parameters and does not implement LoRaWAN.

For TTGO testing, match both peers' complete radio configuration and payload format. The main TTGO packet sketches use 868.0 MHz and sync word `0x12`; the recovered transmitter defaults therefore need adjustment before pairing with them. Selecting the following on the recovered receiver changes frequency and sync word to those values:

```text
preset p2p
apply
status
```

Configuration commands take effect on `apply`. The receiver prints binary data in hexadecimal; it does not parse the Cairn packet fields. The separate `test_rx` experiment expects exactly the six one-byte fields and 64-byte payload used by the current TTGO packet sender. Match CRC, preamble, header mode, and IQ settings explicitly during a new hardware test; matching only frequency and sync word is insufficient.

These are historical test settings, not a regional deployment profile. Check the operating country's permitted occupied bandwidth, radiated power, and airtime before transmitting.

## Compile

Run from the repository root with the STM32 core and RadioLib versions above installed. Build output goes outside the repository.

```sh
arduino-cli compile --fqbn STMicroelectronics:stm32:GenF1:pnum=BLACKPILL_F103C8 --build-path /tmp/cairn-sx1262-tx firmware/samples/sx1262_working/tx
arduino-cli compile --fqbn STMicroelectronics:stm32:GenF1:pnum=BLACKPILL_F103C8 --build-path /tmp/cairn-sx1262-rx firmware/samples/sx1262_working/rx
arduino-cli compile --fqbn STMicroelectronics:stm32:GenF1:pnum=BLACKPILL_F103C8 --build-path /tmp/cairn-sx1262-packet-rx firmware/samples/test_rx
```

All three commands passed during recovery on 22 December 2026:

| Sketch | Flash used of 65,536 bytes | Global RAM used of 20,480 bytes |
| --- | --- | --- |
| `tx` | 41,744 bytes | 1,752 bytes |
| `rx` | 57,916 bytes | 2,276 bytes |
| `test_rx` | 42,400 bytes | 1,752 bytes |

The diagnostic receiver already uses 88% of the selected target's flash; keep that constraint in mind before adding application features. Successful compilation does not verify physical radio communication or uploading.

## Upload with STM32CubeProgrammer

The recovered receiver documentation specifies STM32CubeProgrammer over the serial bootloader. Other historical notes mention `stm32flash`; these are separate upload options, not different MCU targets.

1. Attach a suitable antenna before powering a transmitter. Close any serial monitor using the board's port.
2. Hold the board's KEY/BOOT0 control, press and release RST, then release KEY/BOOT0, following the board's bootloader procedure.
3. In STM32CubeProgrammer, connect through UART using the board's actual serial port. Program the compiled `.ino.bin` at `0x08000000` and verify it.
4. Return BOOT0 to normal execution and reset the board, then open its serial monitor.

The generated files are `/tmp/cairn-sx1262-tx/tx.ino.bin`, `/tmp/cairn-sx1262-rx/rx.ino.bin`, and `/tmp/cairn-sx1262-packet-rx/test_rx.ino.bin`. Select the binary for the intended role. The historical notes do not preserve every CubeProgrammer connection option, so the upload procedure still needs confirmation on the physical board.

Use `arduino-cli board list` to identify the current port. For monitoring, replace `/dev/your-port`:

```sh
arduino-cli monitor -p /dev/your-port -c baudrate=115200
```

## RadioLib argument correction

For the installed RadioLib version, the SX1262 positional signature is:

```text
begin(frequency, bandwidth, spreadingFactor, codingRate, syncWord, power, preambleLength, tcxoVoltage, useRegulatorLDO)
```

The old structured receiver omitted a position and effectively selected a one-symbol preamble and zero TCXO voltage. Its corrected call now supplies `10, 8, 1.6, false` after the sync word, matching the recovered examples' power/preamble/oscillator configuration. The recovered plain-text samples already supplied these arguments correctly.
