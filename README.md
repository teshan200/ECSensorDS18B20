# ECSensorDS18B20

Arduino library for EC measurement with DS18B20 temperature compensation.

## Full documentation
- See [DOCUMENTATION.md](DOCUMENTATION.md) for complete setup, API reference, calibration, formulas, and troubleshooting.

## Features
- EC measurement from analog divider setup
- DS18B20 temperature reading
- Temperature-compensated EC (25°C reference)
- PPM conversion output
- K-factor calibration helper

## Wiring
- EC read pin: analog input (default `A0`)
- EC power pin: analog/digital output (default `A1`)
- DS18B20 data pin: digital pin (default `2`) with 4.7k pull-up to 5V

## Basic use
See `examples/BasicRead/BasicRead.ino`.
