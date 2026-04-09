/* filter.c */
#include "filter.h"
#include <string.h>
#include <stdlib.h>

void filter_init(filter_state_t *state, uint8_t window_size)
{
    /*
     * Clamp window_size to the valid range [1, FILTER_MAX_WINDOW].
     * An invalid size falls back to the maximum rather than leaving
     * the filter in an undefined state.
     */
    if (window_size == 0 || window_size > FILTER_MAX_WINDOW) {
        window_size = FILTER_MAX_WINDOW;
    }
    state->size  = window_size;
    state->head  = 0;
    state->count = 0;
    memset(state->window, 0, sizeof(state->window));
}

/*
 * Comparator for qsort. Returns negative, zero, or positive to indicate
 * whether *a is less than, equal to, or greater than *b.
 */
static int compare_float(const void *a, const void *b)
{
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    if (fa < fb) return -1;
    if (fa > fb) return  1;
    return 0;
}

float filter_sensor_value(filter_state_t *state, float raw_sensor_value)
{
    /* Insert the new sample at the current head position and advance head. */
    state->window[state->head] = raw_sensor_value;
    state->head = (state->head + 1) % state->size;

    /* Increment count only until the window is fully populated. */
    if (state->count < state->size) {
        state->count++;
    }

    /*
     * Sort a copy of the window rather than the window itself.
     * The window array stores samples in circular insertion order, which must
     * be preserved for correct oldest-sample overwriting on the next call.
     * Sorting in-place would corrupt that ordering.
     */
    float sorted[FILTER_MAX_WINDOW];
    memcpy(sorted, state->window, state->count * sizeof(float));
    qsort(sorted, state->count, sizeof(float), compare_float);

    /*
     * Return the median of the sorted window.
     * Odd count:  exact middle element.
     * Even count: average of the two middle elements.
     * Both cases produce a value that is robust against outliers — a spike
     * at either end of the sorted array does not influence the centre.
     */
    uint8_t mid = state->count / 2;
    if (state->count % 2 == 1) {
        return sorted[mid];
    } else {
        return (sorted[mid - 1] + sorted[mid]) / 2.0f;
    }
}