/* buffer.h */
#ifndef BUFFER_H
#define BUFFER_H

#include <stdint.h>

/* Maximum number of filtered samples stored per sensor channel. */
#define BUFFER_SIZE 30

/*
 * Circular (ring) buffer handle.
 *
 * Internally the buffer uses a fixed-size array with two pointers:
 *   head  - index where the next write will occur
 *   tail  - index where the next read will occur
 *   count - number of valid elements currently stored
 *
 * When head == tail and count == 0 the buffer is empty.
 * When head == tail and count == BUFFER_SIZE the buffer is full.
 * Static allocation is used throughout — no heap, safe for embedded targets.
 */
typedef struct {
    float   data[BUFFER_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} buf_handle_t;

/*
 * Initialise the buffer handle to an empty state.
 * Must be called once before any other buffer operation.
 */
void buffer_init(buf_handle_t *handle);

/*
 * Write a new value into the buffer.
 * If the buffer is full the oldest entry is silently discarded (tail advances)
 * before the new value is written, keeping count at BUFFER_SIZE.
 *
 * Returns 1 if an overflow occurred (oldest data was dropped), 0 otherwise.
 */
int buffer_put_value(buf_handle_t *handle, float sensor_data);

/*
 * Read and remove the oldest value from the buffer (FIFO order).
 *
 * Returns  0 on success; *p_sensor_data is set to the retrieved value.
 * Returns -1 if the buffer is empty; *p_sensor_data is left unchanged.
 */
int buffer_get_value(buf_handle_t *handle, float *p_sensor_data);

/*
 * Return the number of valid elements currently stored in the buffer.
 */
uint8_t buffer_count(const buf_handle_t *handle);

/*
 * Copy all current buffer contents into the caller-supplied array in FIFO order
 * (oldest element first) without modifying the buffer state.
 *
 * handle  - source buffer (read-only)
 * data    - destination array; must hold at least max_len floats
 * max_len - maximum number of elements to copy
 *
 * Returns the number of elements actually copied, which equals
 * min(handle->count, max_len).
 */
uint8_t buffer_snapshot(const buf_handle_t *handle, float *data, uint8_t max_len);

#endif /* BUFFER_H */