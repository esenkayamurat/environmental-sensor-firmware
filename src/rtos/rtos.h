/* rtos.h */
#ifndef RTOS_H
#define RTOS_H

#include <pthread.h>
#include <stdint.h>
#include "sensors/sensors.h"
#include "stats/stats.h"

/* Maximum number of sensor sample sets the shared queue can hold at once. */
#define RTOS_QUEUE_SIZE 16

/*
 * One entry in the shared queue — a complete set of readings from all
 * sensor channels captured in a single Producer iteration.
 */
typedef struct {
    float values[SENSOR_COUNT]; /* Measured value for each sensor channel. */
    int   sample_id;            /* Monotonically increasing sequence number. */
} sensor_sample_t;

/*
 * Shared state between the Producer and Consumer threads.
 *
 * The queue is a circular buffer of sensor_sample_t entries protected by a
 * single mutex. Two condition variables coordinate blocking:
 *   cond_not_empty — Consumer waits here when the queue is empty;
 *                    Producer signals it after a successful push.
 *   cond_not_full  — Producer waits here when the queue is full;
 *                    Consumer signals it after a successful pop.
 *
 * All synchronisation primitives are embedded in this struct rather than
 * being global variables so that the module is self-contained and testable.
 */
typedef struct {
    sensor_sample_t queue[RTOS_QUEUE_SIZE];
    int             head;           /* Next write position (Producer advances). */
    int             tail;           /* Next read position  (Consumer advances). */
    int             count;          /* Number of valid entries currently queued. */

    pthread_mutex_t mutex;
    pthread_cond_t  cond_not_empty;
    pthread_cond_t  cond_not_full;

    int             running;        /* Set to 0 by main() to request shutdown.  */
    long            overflow_count; /* Cumulative count of dropped samples.      */
} shared_queue_t;

/*
 * Initialise the shared queue and all synchronisation primitives.
 * Must be called from the main thread before either worker thread is created.
 */
void rtos_queue_init(shared_queue_t *q);

/*
 * Destroy all synchronisation primitives held by the queue.
 * Must be called after both worker threads have been joined.
 */
void rtos_queue_destroy(shared_queue_t *q);

/*
 * Producer thread entry point.
 * Reads all sensor channels at 1 Hz and pushes each sample set onto the
 * shared queue. Blocks when the queue is full until the Consumer frees space.
 * arg must point to a shared_queue_t instance.
 */
void *producer_thread(void *arg);

/*
 * Consumer thread entry point.
 * Pops sample sets from the shared queue, applies the median filter, stores
 * filtered values in per-sensor circular buffers, and triggers a BLE
 * advertisement every BLE_TRIGGER_SAMPLES samples.
 * arg must point to the same shared_queue_t instance passed to producer_thread.
 */
void *consumer_thread(void *arg);

#endif /* RTOS_H */