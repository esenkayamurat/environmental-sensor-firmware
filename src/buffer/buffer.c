/* buffer.c */
#include "buffer.h"
#include <string.h>

void buffer_init(buf_handle_t *handle)
{
    memset(handle->data, 0, sizeof(handle->data));
    handle->head  = 0;
    handle->tail  = 0;
    handle->count = 0;
}

int buffer_put_value(buf_handle_t *handle, float sensor_data)
{
    int overflow = 0;

    if (handle->count == BUFFER_SIZE) {
        /*
         * Buffer is full. Discard the oldest entry by advancing the tail pointer.
         * This implements a "drop oldest" overflow policy, which is standard for
         * sensor buffers where recent data is more valuable than historical data.
         */
        handle->tail = (handle->tail + 1) % BUFFER_SIZE;
        handle->count--;
        overflow = 1;
    }

    handle->data[handle->head] = sensor_data;
    handle->head = (handle->head + 1) % BUFFER_SIZE;
    handle->count++;

    return overflow;
}

int buffer_get_value(buf_handle_t *handle, float *p_sensor_data)
{
    if (handle->count == 0) {
        return -1; /* Buffer is empty, nothing to read. */
    }

    *p_sensor_data = handle->data[handle->tail];
    handle->tail   = (handle->tail + 1) % BUFFER_SIZE;
    handle->count--;

    return 0;
}

uint8_t buffer_count(const buf_handle_t *handle)
{
    return handle->count;
}

uint8_t buffer_snapshot(const buf_handle_t *handle, float *data, uint8_t max_len)
{
    uint8_t n = handle->count < max_len ? handle->count : max_len;
    for (uint8_t i = 0; i < n; i++) {
        /*
         * Read elements in FIFO order starting from the tail pointer.
         * The modulo operation handles wrap-around in the circular layout,
         * so the output array always contains values oldest-to-newest.
         */
        data[i] = handle->data[(handle->tail + i) % BUFFER_SIZE];
    }
    return n;
}