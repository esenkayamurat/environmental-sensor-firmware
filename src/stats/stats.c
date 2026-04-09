/* stats.c */
#include "stats.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/*
 * Comparator passed to qsort for ascending float ordering.
 * Returns negative if *a < *b, positive if *a > *b, zero if equal.
 */
static int compare_float(const void *a, const void *b)
{
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    if (fa < fb) return -1;
    if (fa > fb) return  1;
    return 0;
}

int stats_calculate(const float *data, uint8_t count, sensor_stats_t *out)
{
    if (data == NULL || count == 0 || out == NULL) {
        return -1;
    }

    /*
     * Sort a copy of the input array so that the caller's data is not
     * modified. The sorted copy is only needed within this function for
     * min, max, and median extraction. 256 elements is a safe upper bound
     * given that BUFFER_SIZE is 30.
     */
    float sorted[256];
    memcpy(sorted, data, count * sizeof(float));
    qsort(sorted, count, sizeof(float), compare_float);

    /* Min and max are trivially the first and last elements after sorting. */
    out->min = sorted[0];
    out->max = sorted[count - 1];

    /*
     * Median:
     *   Odd count  — exact middle element of the sorted array.
     *   Even count — arithmetic mean of the two elements straddling the middle.
     */
    uint8_t mid = count / 2;
    if (count % 2 == 1) {
        out->median = sorted[mid];
    } else {
        out->median = (sorted[mid - 1] + sorted[mid]) / 2.0f;
    }

    /*
     * Population standard deviation.
     * Step 1: compute the arithmetic mean over the unsorted original data.
     * Step 2: sum the squared deviations from the mean.
     * Step 3: divide by N (population variance) and take the square root.
     *
     * Population stddev is used rather than sample stddev (N-1 denominator)
     * because the buffer holds the complete measurement window, not a sample
     * drawn from a larger population.
     */
    float sum = 0.0f;
    for (uint8_t i = 0; i < count; i++) {
        sum += data[i];
    }
    float mean = sum / (float)count;

    float variance = 0.0f;
    for (uint8_t i = 0; i < count; i++) {
        float diff = data[i] - mean;
        variance += diff * diff;
    }
    variance /= (float)count;
    out->stddev = sqrtf(variance);

    return 0;
}