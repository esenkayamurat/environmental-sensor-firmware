/* sensors.h */
#ifndef SENSORS_H
#define SENSORS_H

#include <stdint.h>

/*
 * 7-bit I2C addresses as specified in each sensor's datasheet.
 * SHT31 : ADDR pin tied to VSS → 0x44 (alternate 0x45 with ADDR tied to VDD).
 * SCD41 : fixed address, no configuration pin.
 * BMP388: SDO pin tied to GND  → 0x76 (alternate 0x77 with SDO tied to VDD).
 */
#define SHT31_ADDR   0x44
#define SCD41_ADDR   0x62
#define BMP388_ADDR  0x76

/*
 * Sensor channel identifiers.
 * SENSOR_COUNT is not a real sensor — it holds the total number of channels
 * and is used to size arrays that must have one entry per sensor.
 */
typedef enum {
    SENSOR_TEMPERATURE = 0,
    SENSOR_HUMIDITY,
    SENSOR_CO2,
    SENSOR_PRESSURE,
    SENSOR_COUNT
} sensor_t;

/*
 * Read a single value from the specified sensor over I2C.
 *
 * This is the hardware abstraction boundary. Everything above this call
 * (filter, buffer, statistics, BLE) is hardware-independent. Everything
 * below it (I2C transactions, CRC verification, raw-to-float conversion)
 * is platform-specific and isolated here.
 *
 * In this simulation the function delegates to mock_sensor_read(), which
 * returns a random value within a realistic physical range. On real hardware
 * it would perform the full I2C read sequence described in sensors.c.
 *
 * device_address  7-bit I2C address of the sensor to read.
 * sensor_type     Physical quantity to measure.
 *
 * Returns the measured value, or -1.0f if device_address is not recognised.
 */
float i2c_sensor_read(uint8_t device_address, sensor_t sensor_type);

#endif /* SENSORS_H */