# DS3231 Driver

A lightweight driver for the DS3231 real-time clock (RTC) over I2C.

## Scope

This driver intentionally covers only part of the DS3231. It focuses on ISO 8601-style date and time (24-hour clock) and the built-in temperature.

Not supported, among other features:
- Alarms
- 12-hour (AM/PM) mode

## Compatibility

Only tested on ESP32.

## Dependencies

- `Wire.h` (I2C library, included in the Arduino core for ESP32)

## Feedback

Feedback and bug reports are welcome via [GitHub Issues](https://github.com/Formigs/Formigo_RTC_DS3231_TimeTemp/issues).