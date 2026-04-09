/* stats.h */
#ifndef STATS_H
#define STATS_H

#include <stdint.h>

/*
 * Statistical summary computed from one sensor's circular buffer snapshot.
 * All four fields are included in the BLE advertisement payload so that the
 * receiving device can assess both the central tendency and the spread of
 * the measurement window without requesting raw samples.
 */
typedef struct {
    float min;
    float max;
    float median;
    float stddev;
} sensor_stats_t;

/*
 * Compute min, max, median, and population standard deviation for an array
 * of float samples.
 *
 * The function does not modify the input array — sorting is performed on an
 * internal copy.
 *
 * data   Pointer to the sample array. Must not be NULL.
 * count  Number of valid elements in data. Must be > 0.
 * out    Destination struct for the computed statistics. Must not be NULL.
 *
 * Returns  0 on success.
 * Returns -1 if any pointer is NULL or count is zero; *out is left unchanged.
 */
int stats_calculate(const float *data, uint8_t count, sensor_stats_t *out);

#endif /* STATS_H */