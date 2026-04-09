/* race_demo.c
 *
 * Standalone race condition demonstration.
 * Build: gcc -O0 -o race_demo src/rtos/race_demo.c -pthread
 *
 * Two threads each increment a shared counter ITERATIONS times.
 * Expected total: 2 x ITERATIONS = 200,000.
 *
 * Without mutex protection the counter++ statement is not atomic.
 * It compiles to a read-modify-write sequence of three instructions:
 *   LOAD  counter -> register
 *   ADD   register, 1
 *   STORE register -> counter
 * When two threads interleave on these three instructions, one thread's
 * increment can be overwritten by the other, causing silent data loss:
 *
 *   Thread A: LOAD  counter        (reads 5000)
 *   Thread B: LOAD  counter        (reads 5000 — sees the same value)
 *   Thread A: ADD + STORE counter  (counter = 5001)
 *   Thread B: ADD + STORE counter  (counter = 5001 — A's update is lost)
 *
 * The -O0 flag is required. Higher optimisation levels may hoist the load
 * or store into a register across the loop, masking the race condition and
 * producing incorrect results that appear correct.
 */

#include <stdio.h>
#include <pthread.h>

#define ITERATIONS 100000

static long shared_counter = 0;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

/*
 * Unsafe increment — no synchronisation.
 * Demonstrates the race condition: final counter value will be less than
 * 2 * ITERATIONS due to lost updates.
 */
static void *increment_unsafe(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        shared_counter++; /* Non-atomic: LOAD, ADD, STORE can interleave. */
    }
    return NULL;
}

/*
 * Safe increment — mutex-protected critical section.
 * The mutex ensures that only one thread executes the read-modify-write
 * at a time, guaranteeing a final count of exactly 2 * ITERATIONS.
 */
static void *increment_safe(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock(&mtx);
        shared_counter++;
        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;

    /* Run without mutex and observe lost increments. */
    shared_counter = 0;
    pthread_create(&t1, NULL, increment_unsafe, NULL);
    pthread_create(&t2, NULL, increment_unsafe, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    printf("Mutex OFF | Expected: %d | Actual: %ld | Lost: %ld\n",
           2 * ITERATIONS, shared_counter,
           (long)(2 * ITERATIONS) - shared_counter);

    /* Run with mutex and confirm zero data loss. */
    shared_counter = 0;
    pthread_create(&t1, NULL, increment_safe, NULL);
    pthread_create(&t2, NULL, increment_safe, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    printf("Mutex ON  | Expected: %d | Actual: %ld | Lost: %ld\n",
           2 * ITERATIONS, shared_counter,
           (long)(2 * ITERATIONS) - shared_counter);

    return 0;
}