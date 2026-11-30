# Solar Panel Data Logger and Pump Control

Solar test instrumentation that records electrical and temperature readings and supports scheduled pump relay control.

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
