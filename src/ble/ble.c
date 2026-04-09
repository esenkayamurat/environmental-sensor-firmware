/* ble.c */
#include "ble.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void ble_init(void)
{
    /*
     * On real hardware this function would initialise the BLE SoftDevice stack:
     *   nrf_sdh_enable_request()        - enable the SoftDevice hardware abstraction
     *   sd_ble_gap_address_set()        - configure the device MAC address
     *   sd_ble_gap_adv_set_configure()  - set advertisement interval and payload
     *   sd_ble_gap_adv_start()          - begin broadcasting
     *
     * In this simulation, initialisation is acknowledged with a log message only.
     */
    printf("[BLE] Module initialised. Advertisement interval: %d s\n", BLE_ADV_INTERVAL_SEC);
}

/*
 * Print the raw advertisement payload as a hex dump.
 * This represents exactly what a BLE scanner (mobile app, sniffer) would observe
 * over the air.
 */
static void print_hex_dump(const uint8_t *buf, uint8_t len)
{
    printf("[BLE] Packet (hex): ");
    for (uint8_t i = 0; i < len; i++) {
        printf("%02X ", buf[i]);
    }
    printf("\n");
}

void ble_advertise(const sensor_stats_t *stats_array, uint8_t sensor_count)
{
    /* Timestamp the advertisement event for logging purposes. */
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    printf("\n[BLE] ==============================\n");
    printf("[BLE] Advertisement — %02d:%02d:%02d\n",
           t->tm_hour, t->tm_min, t->tm_sec);

    static const char *names[] = {
        "TEMP", "HUM ", "CO2 ", "PRES"
    };
    static const char *units[] = {
        "C  ", "%RH", "ppm", "hPa"
    };

    /*
     * Build the BLE advertisement payload following the AD Structure format
     * defined in the Bluetooth Core Specification (Vol 3, Part C, Section 11).
     * Each AD Structure consists of: [Length][Type][Data...].
     */
    uint8_t payload[BLE_MAX_PAYLOAD];
    uint8_t pos = 0;

    /* AD Structure 1: Flags
     * Signals that the device is in General Discoverable Mode
     * and does not support BR/EDR (Classic Bluetooth). */
    payload[pos++] = 0x02;   /* Length: 2 bytes follow */
    payload[pos++] = 0x01;   /* AD Type: Flags */
    payload[pos++] = 0x06;   /* Flags value: General Discoverable | BR/EDR Not Supported */

    /* AD Structure 2: Manufacturer Specific Data — Company Identifier
     * The company ID is encoded in little-endian order as required by the spec. */
    payload[pos++] = 0x03;
    payload[pos++] = 0xFF;                          /* AD Type: Manufacturer Specific */
    payload[pos++] = (BLE_COMPANY_ID & 0xFF);       /* Company ID low byte  */
    payload[pos++] = (BLE_COMPANY_ID >> 8) & 0xFF;  /* Company ID high byte */

    /*
     * AD Structure 3: Sensor statistics payload (continuation of Manufacturer Specific data).
     *
     * Each sensor contributes 4 floats (min, max, median, stddev) = 16 bytes.
     * Four sensors would require 64 bytes total, which exceeds the BLE 4.x
     * advertisement limit of 31 bytes. On real hardware this would require either:
     *   - BLE 5.x Extended Advertising (up to 255 bytes), or
     *   - Splitting the payload across multiple advertisement events.
     * In this simulation the full payload is logged regardless of the size limit.
     */
    printf("[BLE] --- Sensor Summary ---\n");
    for (uint8_t i = 0; i < sensor_count && i < SENSOR_COUNT; i++) {
        printf("[BLE] %s | min:%7.2f %s | max:%7.2f %s | "
               "med:%7.2f %s | std:%6.2f\n",
               names[i],
               stats_array[i].min,    units[i],
               stats_array[i].max,    units[i],
               stats_array[i].median, units[i],
               stats_array[i].stddev);

        /*
         * Write each float as 4 bytes in little-endian order.
         * On ARM Cortex-M targets (little-endian by default) memcpy produces
         * the correct byte order without any manual byte swapping.
         */
        if (pos + 16 <= BLE_MAX_PAYLOAD) {
            memcpy(&payload[pos], &stats_array[i].min,    4); pos += 4;
            memcpy(&payload[pos], &stats_array[i].max,    4); pos += 4;
            memcpy(&payload[pos], &stats_array[i].median, 4); pos += 4;
            memcpy(&payload[pos], &stats_array[i].stddev, 4); pos += 4;
        }
    }

    print_hex_dump(payload, pos);
    printf("[BLE] ==============================\n");
}