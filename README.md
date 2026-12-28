# ButteRFly, a WHAD-compatible firmware for nRF52-based USB dongles

[![C/C++ compilation CI](https://github.com/whad-team/butterfly/actions/workflows/compile.yml/badge.svg)](https://github.com/whad-team/butterfly/actions/workflows/compile.yml)

## Introduction

ButteRFly is a firmware specifically designed to be used with [WHAD](https://github.com/whad-team/whad-client)
that provides the following features:

- Bluetooth Low Energy connection sniffing, scanning, hijacking and PDU injection
- ZigBee sniffing, scanning and packet injection
- Nordic Semiconductor's Enhanced ShockBurst protocol sniffing, scanning and packet injection
- Logitech Unifying sniffing, scanning and packet injection

## Installation 

Follow [WHAD's documentation instructions](https://whad.readthedocs.io/en/stable/device/compat.html#makerdiary-nrf52840-mdk-usb-dongle) to install this firmware on a Makerdiary nRF52 MDK USB dongle
or a Nordic's nRF52 dongle.

## Update without a reset button

Open and close the serial port of the dongle at 1200 baud, it then restarts into its bootloader:

```
python3 -c "import serial; serial.Serial('/dev/ttyACM0', 1200).close()"
```

This works with the UF2 bootloader from Adafruit, and with the bootloader from Nordic on boards that connect
P0.19 to the reset pin, like Nordic's nRF52840 dongle (PCA10059).

## Reference

ButteRFly has been initially released as a proof-of-concept by Romain Cayre in his presentation
at IEEE/IFIP International Conference on Dependable Systems and Networks (DSN), Jun 2021, Taipei (virtual), Taiwan.
The related paper is [available here](https://laas.hal.science/hal-03193297v2/file/injectable_final_version.pdf).