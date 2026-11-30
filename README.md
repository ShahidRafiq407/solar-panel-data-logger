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
