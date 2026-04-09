/* ble.h */
#ifndef BLE_H
#define BLE_H

#include <stdint.h>
#include "stats/stats.h"
#include "sensors/sensors.h"

/* BLE advertisement broadcast interval in seconds. */
#define BLE_ADV_INTERVAL_SEC  30

/*
 * Simulated Borda company identifier (16-bit, little-endian in packet).
 * On a production device this value must be registered with the Bluetooth SIG.
 */
#define BLE_COMPANY_ID        0x0DAC

/*
 * Maximum advertisement payload length defined by the BLE 4.x specification.
 * BLE 5.x Extended Advertising supports up to 255 bytes.
 */
#define BLE_MAX_PAYLOAD       31

/*
 * Holds the statistics for all sensors in a single BLE packet.
 * On real hardware this struct would be declared with __attribute__((packed))
 * to prevent the compiler from inserting alignment padding bytes, ensuring
 * the serialised byte layout matches the intended packet format exactly.
 */
typedef struct {
    uint16_t company_id;
    uint8_t  sensor_count;
    struct {
        uint8_t sensor_id;
        float   min;
        float   max;
        float   median;
        float   stddev;
    } sensors[SENSOR_COUNT];
} ble_payload_t;

/*
 * Initialise the BLE module.
 * On real hardware: enables the SoftDevice, configures GAP parameters,
 * sets the advertisement interval, and starts broadcasting.
 * In simulation: logs an initialisation message.
 */
void ble_init(void);

/*
 * Broadcast the computed sensor statistics as a BLE advertisement packet.
 * On real hardware: encodes the payload and calls sd_ble_gap_adv_set_configure().
 * In simulation: prints a human-readable summary and a hex dump of the packet.
 *
 * stats_array  - array of computed statistics, one entry per sensor
 * sensor_count - number of valid entries in stats_array
 */
void ble_advertise(const sensor_stats_t *stats_array, uint8_t sensor_count);

#endif /* BLE_H */