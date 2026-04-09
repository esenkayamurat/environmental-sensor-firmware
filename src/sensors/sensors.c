/* sensors.c */
#include "sensors.h"
#include <stdlib.h>
#include <time.h>

/*
 * Generate a plausible mock reading for the requested sensor type.
 *
 * Each sensor type maps to a realistic physical range so that the rest of
 * the pipeline (filter, statistics, BLE) processes values that resemble
 * real-world data. rand() returns a value in [0, RAND_MAX]; dividing by
 * RAND_MAX produces a uniform float in [0.0, 1.0] which is then scaled
 * to the target range.
 *
 * On real hardware this function is removed entirely. i2c_sensor_read()
 * instead performs the actual I2C transaction and converts raw register
 * bytes to a calibrated float value.
 */
static float mock_sensor_read(sensor_t sensor_type)
{
    float r = (float)rand() / (float)RAND_MAX;

    switch (sensor_type) {
        case SENSOR_TEMPERATURE: return 15.0f  + r * 25.0f;   /* 15 – 40  °C   */
        case SENSOR_HUMIDITY:    return 30.0f  + r * 60.0f;   /* 30 – 90  %RH  */
        case SENSOR_CO2:         return 400.0f + r * 1600.0f; /* 400 – 2000 ppm */
        case SENSOR_PRESSURE:    return 950.0f + r * 60.0f;   /* 950 – 1010 hPa */
        default:                 return 0.0f;
    }
}

/*
 * Hardware abstraction layer for I2C sensor reads.
 *
 * This function presents a single uniform interface to the rest of the
 * firmware regardless of whether real hardware or a simulation is used.
 * Swapping the implementation requires changing only this function.
 *
 * On real hardware the function would execute the following I2C sequence:
 *   1. Assert START condition on the bus.
 *   2. Transmit device_address with the WRITE bit set.
 *   3. Send the measurement trigger command (e.g. 0x2C06 for SHT31
 *      single-shot high-repeatability mode).
 *   4. Wait for the sensor's measurement time (e.g. 15 ms for SHT31).
 *   5. Transmit device_address with the READ bit set and clock in the data.
 *   6. Verify the appended CRC-8 checksum to detect bus corruption.
 *   7. Convert the raw ADC counts to a calibrated float using the
 *      sensor-specific formula from the datasheet.
 *
 * Parameters:
 *   device_address  7-bit I2C address of the target sensor.
 *   sensor_type     Which physical quantity to read.
 *
 * Returns the measured value as a float, or -1.0f if the address is not
 * recognised. On real hardware an unrecognised address would produce an
 * I2C NACK, which the HAL would surface as an error code.
 */
float i2c_sensor_read(uint8_t device_address, sensor_t sensor_type)
{
    if (device_address != SHT31_ADDR &&
        device_address != SCD41_ADDR &&
        device_address != BMP388_ADDR) {
        return -1.0f;
    }

    return mock_sensor_read(sensor_type);
}