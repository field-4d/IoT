# Base Edge Router (BER) in Field4D (F4D) Outdoor Plant Phenotyping iIoT Framework

| ![Field4D Logo](https://avatars.githubusercontent.com/u/71197432?v=4) | ![Yellow Ribbon](https://upload.wikimedia.org/wikipedia/commons/thumb/d/d0/Yellow_ribbon.svg/200px-Yellow_ribbon.svg.png) |
|:----------------------:|:----------------------:|

## Description

[F4D (Field4D) outdoor plant phenotyping iIoT framework](https://github.com/field4d/field4d): Base Edge Router (BER) firmware source code.

---

## Overview

The Base Edge Router (BER) functions as the RPL root node, TSCH coordinator, and UDP server within a Wireless Sensor Network (WSN). It ensures efficient power management, minimal data loss, and continuous spatiotemporal data flow through UDP-to-JSON encapsulation, supporting seamless integration within the Field4D (F4D) ecosystem.

## Hardware Implementation

- **TI CC2650 LaunchPad:** A wireless MCU featuring a 32-bit ARM® Cortex®-M3 processor at 48 MHz, designed for reliable wireless communication and low-power operations in outdoor phenotyping applications.

## SimpleLink Software Environment

The SimpleLink software environment offers modular wireless connectivity with TI Drivers, NoRTOS support, and a Core SDK provided as a git submodule. It supports UART, SPI, I2C, and other peripherals, with configurable options in `project-conf.h` for memory and code optimization.

## Usage

This firmware is tailored for `TARGET=simplelink BOARD=launchpad/cc2650`.

### Prerequisites

Install all required toolchains as per the Contiki-NG documentation.

### Building the Firmware

In the project root, execute:

```shell
make distclean
make TARGET=simplelink BOARD=launchpad/cc2650
```

## Payloads the BER decodes (version 2.0.3)

The BER dispatches a UDP payload (port 1234) on its length. The lengths 2, 12, 16, 32, 68 and 76 keep their meaning; a packed
layout never uses them. Every decoded payload is printed as one `JSON_START` / `JSON_END` record.

| bytes | sender | printed |
|---|---|---|
| 2 | ping | `PING received from: ...` |
| 12 | IMF4D SP-v2, old advanced payload | co2_ppm, air_velocity, package_number |
| 16 | IMF4D SP-v2, advanced payload with VBAT | co2_ppm, air_velocity, vbat_mv, package_number |
| 68 | SP-v1 | light, battery_t, battery, bmp_press, bmp_temp, hdc_temp, hdc_humidity, package_number |
| 76 | IMF4D SP-v2, base payload (19 little-endian int32) | the 19 base keys |
| 44, 50, 56 | IMF4D SP-v2, packed payload (packing A, below) | the 19 base keys, then the IIS3DHHC keys (layout 2), then co2_ppm, air_velocity, vbat_mv (with the tail) |

### The packed payload (ber-packed.c)

All multi-byte fields are little-endian. Byte 0 is the header:

| bits | meaning |
|---|---|
| 7-4 | layout: 1 = set 1 (today's sensors); 2 = set 2 (with the IIS3DHHC); 3 = set 2 with the accelerometer read failed (its 6 bytes are ignored, no accelerometer keys are printed); 0 and 4 to 15 reserved, rejected |
| 0 | T: the 6-byte tail follows the base |
| 1 | CO2 read failed (its slot is 0, printed as -1); only with T = 1 |
| 2 | airflow read failed (slot 0, printed as -1.00, case 16's -100); only with T = 1 |
| 3 | VBAT read failed (slot 0, printed as -1); only with T = 1 |

The length must be `base_len(layout) + 6 * T`, with base_len(1) = 44 and base_len(2) = base_len(3) = 50. A reserved layout,
a length that does not match the header, or a failure bit with T = 0 is rejected: the BER logs one line
(`Packed payload rejected: ...`) and prints no JSON.

Layout 1, set 1 (44 bytes, 50 with the tail); the index is the field's place in the SP's `PayloadBaseBuffer` (from 0):

| offset | field (index) | type | unit, as case 76 |
|---|---|---|---|
| 0 | header | uint8 | |
| 1-3 | BMP390 U18 pressure (0) | uint24 | 0.01 Pa (printed /10000, hPa) |
| 4-5 | BMP390 U18 temperature (1) | int16 | 0.01 C |
| 6-8 | BMP390 U19 pressure (2) | uint24 | 0.01 Pa |
| 9-10 | BMP390 U19 temperature (3) | int16 | 0.01 C |
| 11-22 | HDC2010 U13, U16, U17, temperature then humidity (4 to 9) | int16 x 6 | 0.01 C, 0.01 %RH |
| 23-32 | OPT3001 U1 to U5 (10 to 14) | uint16 x 5: `(e << 12) or (v >> e)`, e the smallest that makes `v >> e < 4096` | centilux = `(word & 0xFFF) << (word >> 12)` |
| 33-35 | ZTP-315 ambient (15) | int24 | 0.01 C |
| 36-38 | ZTP-315 object (16) | int24 | 0.01 C |
| 39-40 | batmon (17) | int16 | mV |
| 41-43 | package_number (18) | uint24 | count |
| tail 44-45 | CO2 | uint16 | ppm (bit 1: failed) |
| tail 46-47 | airflow | uint16 | F662 word, printed /100 (bit 2: failed) |
| tail 48-49 | VBAT | uint16 | mV (bit 3: failed) |

Layout 2, set 2 (50 bytes, 56 with the tail): bytes 0 to 43 as layout 1 (header nibble 2), then bytes 44 to 49 the IIS3DHHC
x, y and z as int16 (the chip's own word, 0.076 mg/digit), printed in mg with 3 decimals as `iis3dhhc_x_acceleration`,
`iis3dhhc_y_acceleration` and `iis3dhhc_z_acceleration`; then the tail at 50 to 55. Layouts 2 and 3 are provisional until the
IIS3DHHC driver exists. The SP's failure value 999 is sent and printed as a value, as in case 76.

The host test (`test/`, `make -C test all`) checks the decoder, the printed JSON against the 2.0.2 BER's own output (7fe581df)
and its negative controls; see `test/README.md`.

## License

MIT License

## Contributors

- **Idan Ifrach**, Hebrew University of Jerusalem, Israel
  [idan.ifrachi@mail.huji.ac.il](mailto:idan.ifrachi@mail.huji.ac.il) | [LinkedIn](https://www.linkedin.com/in/ifrachi/) | [ORCID](https://orcid.org/0009-0000-0552-0935)

## References

![Logo](https://raw.githubusercontent.com/contiki-ng/contiki-ng.github.io/master/images/logo/Contiki_logo_1RGB.png)

**Contiki-NG: The OS for Next Generation IoT Devices**
Contiki-NG is an open-source OS for IoT devices, focusing on secure, reliable low-power communication with standards like IPv6/6LoWPAN, 6TiSCH, RPL, and CoAP.

- [GitHub repository](https://github.com/contiki-ng/contiki-ng)
- [Documentation](https://docs.contiki-ng.org/)
- [Releases](https://github.com/contiki-ng/contiki-ng/releases)
- [Website](http://contiki-ng.org)

## Contact

For support, contact <greenroom.lab@mail.huji.ac.il>
