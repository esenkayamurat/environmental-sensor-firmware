/* rtos.c */
#include "rtos.h"
#include "sensors/sensors.h"
#include "filter/filter.h"
#include "buffer/buffer.h"
#include "stats/stats.h"
#include "ble/ble.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

/* Producer sampling rate: 1 Hz = 1,000,000 microseconds between readings. */
#define PRODUCER_INTERVAL_US   1000000

/*
 * Number of samples the Consumer must process before triggering a BLE
 * advertisement. Set to 10 for simulation; on real hardware this would
 * be 30 to match the 30-second advertisement interval at 1 Hz.
 */
#define BLE_TRIGGER_SAMPLES    10

/*
 * Optional artificial delay injected into the Consumer after each sample is
 * processed. Used to simulate a slow consumer (Scenario 3). Compiled in via:
 *   -DCONSUMER_SLOW_US=3000000
 * Defaults to 0 (no delay) when not specified on the command line.
 */
#ifndef CONSUMER_SLOW_US
#define CONSUMER_SLOW_US       0
#endif

/* I2C addresses and display names for each sensor channel. */
static const uint8_t sensor_addrs[SENSOR_COUNT] = {
    SHT31_ADDR,
    SHT31_ADDR,
    SCD41_ADDR,
    BMP388_ADDR
};

static const char *sensor_names[SENSOR_COUNT] = {
    "TEMP", "HUM ", "CO2 ", "PRES"
};

/* ------------------------------------------------------------------ */
/* Queue operations                                                     */
/* ------------------------------------------------------------------ */

void rtos_queue_init(shared_queue_t *q)
{
    memset(q, 0, sizeof(*q));
    q->running = 1;

    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->cond_not_empty, NULL);
    pthread_cond_init(&q->cond_not_full, NULL);
}

void rtos_queue_destroy(shared_queue_t *q)
{
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->cond_not_empty);
    pthread_cond_destroy(&q->cond_not_full);
}

/* ------------------------------------------------------------------ */
/* Producer thread                                                      */
/* ------------------------------------------------------------------ */

void *producer_thread(void *arg)
{
    shared_queue_t *q = (shared_queue_t *)arg;
    int sample_id = 0;

    printf("[PRODUCER] Thread started\n");

    while (q->running) {
        /*
         * Read all sensor channels before acquiring the mutex.
         * I2C transactions can take several hundred microseconds; holding the
         * mutex during that time would unnecessarily block the Consumer.
         */
        sensor_sample_t sample;
        sample.sample_id = ++sample_id;

        for (int s = 0; s < SENSOR_COUNT; s++) {
            sample.values[s] = i2c_sensor_read(sensor_addrs[s], (sensor_t)s);
        }

        printf("[PRODUCER] Sample #%d acquired\n", sample_id);

        pthread_mutex_lock(&q->mutex);

        /*
         * Block while the queue is full and the system is still running.
         * pthread_cond_wait atomically releases the mutex and suspends the
         * thread; when cond_not_full is signalled the mutex is re-acquired
         * before the function returns, so the queue state check is safe.
         */
        while (q->count == RTOS_QUEUE_SIZE && q->running) {
            printf("[PRODUCER] Queue full, waiting...\n");
            pthread_cond_wait(&q->cond_not_full, &q->mutex);
        }

        /* Exit cleanly if the shutdown flag was set while we were waiting. */
        if (!q->running) {
            pthread_mutex_unlock(&q->mutex);
            break;
        }

        q->queue[q->head] = sample;
        q->head = (q->head + 1) % RTOS_QUEUE_SIZE;
        q->count++;

        printf("[PRODUCER] Sample written to queue (fill: %d/%d)\n",
               q->count, RTOS_QUEUE_SIZE);

        /* Notify the Consumer that at least one item is now available. */
        pthread_cond_signal(&q->cond_not_empty);
        pthread_mutex_unlock(&q->mutex);

        usleep(PRODUCER_INTERVAL_US);
    }

    printf("[PRODUCER] Thread stopped\n");
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Consumer thread                                                      */
/* ------------------------------------------------------------------ */

/*
 * Per-sensor filter and buffer instances owned exclusively by the Consumer.
 * No mutex protection is needed for these because only the Consumer thread
 * ever accesses them.
 */
static filter_state_t con_filters[SENSOR_COUNT];
static buf_handle_t   con_buffers[SENSOR_COUNT];
static int            con_sample_count = 0;

void *consumer_thread(void *arg)
{
    shared_queue_t *q = (shared_queue_t *)arg;

    for (int s = 0; s < SENSOR_COUNT; s++) {
        filter_init(&con_filters[s], 5);
        buffer_init(&con_buffers[s]);
    }

    printf("[CONSUMER] Thread started\n");

    while (1) {
        pthread_mutex_lock(&q->mutex);

        /*
         * Block while the queue is empty and the system is still running.
         * The while loop guards against spurious wake-ups: if
         * pthread_cond_wait returns but count is still 0, we go back to
         * sleep rather than attempting to read from an empty queue.
         */
        while (q->count == 0 && q->running) {
            pthread_cond_wait(&q->cond_not_empty, &q->mutex);
        }

        /* If the queue is still empty after waking and running is 0, exit. */
        if (q->count == 0 && !q->running) {
            pthread_mutex_unlock(&q->mutex);
            break;
        }

        sensor_sample_t sample = q->queue[q->tail];
        q->tail = (q->tail + 1) % RTOS_QUEUE_SIZE;
        q->count--;

        printf("[CONSUMER] Sample #%d dequeued (remaining: %d)\n",
               sample.sample_id, q->count);

        /* Signal the Producer that a slot has been freed. */
        pthread_cond_signal(&q->cond_not_full);
        pthread_mutex_unlock(&q->mutex);

        /*
         * All processing happens outside the critical section.
         * Filtering and statistics can be time-consuming; keeping them
         * outside the mutex allows the Producer to continue writing new
         * samples concurrently.
         */

        /* Artificial processing delay for the slow-consumer scenario. */
        if (CONSUMER_SLOW_US > 0) {
            usleep(CONSUMER_SLOW_US);
        }

        con_sample_count++;

        for (int s = 0; s < SENSOR_COUNT; s++) {
            float filtered = filter_sensor_value(&con_filters[s],
                                                  sample.values[s]);
            int ov = buffer_put_value(&con_buffers[s], filtered);

            if (ov) {
                printf("[CONSUMER][WARN] Sensor %s buffer overflow — "
                       "oldest data discarded\n", sensor_names[s]);
            }
        }

        /* Trigger a BLE advertisement every BLE_TRIGGER_SAMPLES samples. */
        if (con_sample_count % BLE_TRIGGER_SAMPLES == 0) {
            float snapshot[BUFFER_SIZE];
            sensor_stats_t stats[SENSOR_COUNT];

            for (int s = 0; s < SENSOR_COUNT; s++) {
                uint8_t n = buffer_snapshot(&con_buffers[s],
                                             snapshot, BUFFER_SIZE);
                stats_calculate(snapshot, n, &stats[s]);
            }

            ble_advertise(stats, SENSOR_COUNT);
        }
    }

    printf("[CONSUMER] Thread stopped\n");
    return NULL;
}