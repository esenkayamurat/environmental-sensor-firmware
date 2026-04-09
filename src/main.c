/* main.c */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

#include "rtos/rtos.h"
#include "ble/ble.h"

int main(void)
{
    /* Seed the PRNG once at startup so mock sensor values differ each run. */
    srand((unsigned int)time(NULL));

    ble_init();

    shared_queue_t queue;
    rtos_queue_init(&queue);

    /*
     * Spawn the Producer and Consumer threads.
     * Both receive a pointer to the same shared_queue_t so they operate on
     * the same mutex, condition variables, and circular queue.
     */
    pthread_t prod, cons;
    pthread_create(&prod, NULL, producer_thread, &queue);
    pthread_create(&cons, NULL, consumer_thread, &queue);

    /*
     * Run for 15 seconds. At 1 Hz with BLE_TRIGGER_SAMPLES = 10 this
     * produces at least one BLE advertisement, enough to verify the full
     * pipeline in a short test run.
     */
    sleep(15);

    /*
     * Signal both threads to stop.
     * Setting running = 0 under the mutex prevents a race where a thread
     * checks running just before we set it and then blocks forever on a
     * condition variable. Broadcasting both conditions wakes any thread
     * that is currently waiting so it can observe the updated flag.
     */
    pthread_mutex_lock(&queue.mutex);
    queue.running = 0;
    pthread_cond_broadcast(&queue.cond_not_empty);
    pthread_cond_broadcast(&queue.cond_not_full);
    pthread_mutex_unlock(&queue.mutex);

    pthread_join(prod, NULL);
    pthread_join(cons, NULL);

    rtos_queue_destroy(&queue);

    printf("\n=== Program finished ===\n");
    return 0;
}