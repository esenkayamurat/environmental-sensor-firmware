# Borda Academy 2026 — Environmental Sensor Firmware

Simulated embedded firmware for an IoT environmental sensing device.
Reads temperature, humidity, CO2 and pressure at 1 Hz,
filters with a moving median, stores in a circular buffer,
and broadcasts statistics over BLE every 30 seconds.

## Project Structure
src/
├── sensors/   # I2C abstraction layer (simulated)
├── filter/    # Moving median filter
├── buffer/    # Circular buffer
├── stats/     # Statistical analysis (min/max/median/stddev)
├── ble/       # BLE advertisement simulation
├── rtos/      # Producer-Consumer threads (pthread)
└── main.c
report/
└── report.md

## Build

```bash
make          # Normal build
make re       # Clean + build
```

## Run

```bash
# Normal operation
./borda_env

# Slow consumer scenario (consumer 3x slower than producer)
make clean
make CFLAGS="-Wall -Wextra -g -O2 -Isrc -MMD -MP -DCONSUMER_SLOW_US=3000000"
./borda_env

# Race condition demo (standalone)
gcc -O0 -o race_demo src/rtos/race_demo.c -pthread && ./race_demo
```

## Sensors (simulated)

| Sensor | Type | I2C Address | Range |
|--------|------|-------------|-------|
| Sensirion SHT31 | Temperature | 0x44 | 15–40 °C |
| Sensirion SHT31 | Humidity | 0x44 | 30–90 %RH |
| Sensirion SCD41 | CO2 | 0x62 | 400–2000 ppm |
| Bosch BMP388 | Pressure | 0x76 | 950–1010 hPa |

## Hardware Note

No physical hardware was used. The system is designed with a
hardware abstraction layer — `i2c_sensor_read()` wraps `mock_sensor_read()`
which generates realistic random values. On real hardware, only
the mock layer needs to be replaced.