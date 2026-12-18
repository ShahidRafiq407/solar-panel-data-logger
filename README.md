# Solar Panel Data Logger and Pump Control

Solar test instrumentation that records electrical and temperature readings and supports scheduled pump relay control.

**Full build guide:** wiring, parts list, firmware notes and bench photos are in the [complete Solar Panel Data Logger and Pump Control guide on SMB Robotics](https://smbrobotic.com/robotics-build-guides/solar-panel-data-logger-and-pump-control/).

**Stage** · Firmware prototype

## System overview

```mermaid
flowchart TD
    n0["PV electrical and temperature sensors"] --> n1["Calibrated acquisition"]
    n1["Calibrated acquisition"] --> n2["RTC timebase and SD logging"]
    n2["RTC timebase and SD logging"] --> n3["Recorded measurements"]
```

## Project notes

- Firmware variants collect calibrated voltage and current measurements alongside panel and coolant temperatures.
- An RTC timestamps the readings as they are written to SD storage.

## Components

| Component | Use | Verified model or detail |
| --- | --- | --- |
| Arduino-family controller | Acquires and logs readings | Board model unspecified in selected source revision |
| Voltage and current measurement channels | Acquire conditioned panel readings | Separate ADC channels |
| DHT11 | Measures the surrounding conditions | Digital data interface |
| DS18B20 probes | Measure temperatures on the shared bus | OneWire interface |
| DS3231 RTC and SD card interface | Timestamp and store readings | RTC plus SPI-connected SD interface |
| Pump relay command | Represents the scheduled control request | Controller logic output |

## Pin assignments

| Board | Signal | Pin | Notes |
| --- | --- | --- | --- |
| Arduino logger (board unspecified) | Voltage ADC input | A0 | Conditioned measurement input. |
| Arduino logger (board unspecified) | Current ADC input | A1 | Conditioned measurement input. |
| Arduino logger (board unspecified) | DHT11 data | D2 | Ambient temperature and humidity input. |
| Arduino logger (board unspecified) | DS18B20 OneWire bus | D3 | Temperature sensor data. |
| Arduino logger (board unspecified) | Pump relay command | D4 | Controller logic output. |
| Arduino logger (board unspecified) | SD chip select | D10 | SD logging interface chip select. |

## Setup and verification

1. Use the four-temperature relay logger revision to match this table.
2. Check that the RTC timestamp and SD log advance using known safe input readings.
3. Verify the scheduled relay command with an indicator and the pump disconnected.

## Configuration notes

- Pin source: 4-temp-relay-solar monitoring system.cpp, SHA-256 prefix 52eedffd97b4. The exact Arduino model and default buses are not specified in this revision.

## Source files

- [source/firmware/four-temperature-relay-logger.cpp](source/firmware/four-temperature-relay-logger.cpp)
- [source/firmware/four_temperature_logger/dependencies.txt](source/firmware/four_temperature_logger/dependencies.txt)
- [source/firmware/four_temperature_logger/four_temperature_logger.ino](source/firmware/four_temperature_logger/four_temperature_logger.ino)

## Release notes

- This Arduino sketch is based on the four-temperature relay logger revision. It reports scheduled pump requests over serial with the pump output kept at high impedance.

## Project images

![Physical front-cooling PV test setup shown in the original project paper.](assets/images/solar-panel-field-setup.webp)
*Physical front-cooling PV test setup shown in the original project paper.*

![Original project block diagram for the solar data logger.](assets/logger-block-diagram.webp)
*Original project block diagram for the solar data logger.*

## Built by SMB Robotics

This project was built and tested by [SMB Robotics](https://smbrobotic.com/), an engineering team in Pakistan. Browse more open builds in our [ESP32 project ideas we have actually built](https://smbrobotic.com/esp32-project-ideas/). Need a custom version? See our [custom robotics services](https://smbrobotic.com/custom-robotics-services/) and [custom PCB design services](https://smbrobotic.com/custom-pcb-design-services/).
