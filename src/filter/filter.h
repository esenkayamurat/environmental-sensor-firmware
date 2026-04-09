/* filter.h */
#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>

/* Hard upper bound on the window size, sized for static allocation. */
#define FILTER_MAX_WINDOW 32

/*
 * Per-sensor filter state.
 *
 * The window array acts as a circular buffer of the most recent 'size' samples.
 * head always points to the slot that will receive the next incoming sample,
 * overwriting the oldest value once the window is fully populated.
 *
 * Static allocation only — no heap usage, safe for bare-metal embedded targets.
 */
typedef struct {
    float   window[FILTER_MAX_WINDOW]; /* Circular sample window              */
    uint8_t head;                      /* Index of the next write position    */
    uint8_t count;                     /* Number of valid samples in window   */
    uint8_t size;                      /* Configured window length (1..32)    */
} filter_state_t;

/*
 * Initialise a filter state to empty with the given window size.
 * If window_size is 0 or exceeds FILTER_MAX_WINDOW it is clamped to
 * FILTER_MAX_WINDOW. Must be called once before filter_sensor_value().
 */
void filter_init(filter_state_t *state, uint8_t window_size);

/*
 * Feed a new raw sample into the filter and return the filtered output.
 *
 * Implements a moving median: the window is sorted on every call and the
 * middle value is returned. Before the window is fully populated, the median
 * is computed over however many samples have been collected so far, so the
 * filter produces a valid output from the very first sample.
 *
 * Time complexity: O(n log n) per call where n = window size.
 * This is acceptable for the 1 Hz sampling rate used in this project.
 */
float filter_sensor_value(filter_state_t *state, float raw_sensor_value);

#endif /* FILTER_H */