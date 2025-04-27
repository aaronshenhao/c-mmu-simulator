/*
* Defines a simple fixed-size queue that stores uint32_t values,
* suitable for 32 bit addresses.
*
* A minimal circular buffer implementation for the FIFO algorithm.
*/

#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include "queue.h"

/*
* Initializes the given queue, given an initialized buffer array.
*
* Returns true on success, false on error.
*/
bool queue_init(Queue *queue, PageNumber *buffer, size_t capacity) {
    // Validate arguments
    if (!queue || !buffer || capacity <= 0) {
        return false;
    }

    queue->buffer = buffer;
    queue->head = 0;
    queue->tail = 0; // Where we'll write to
    queue->size = 0;
    queue->capacity = capacity;
    return true;
}

/*
* Queues an item to the end of the queue.
*
* Returns true on success, false on failure.
*/
bool queue_enqueue(Queue *queue, PageNumber item) {
    // Check if there is space available
    if (queue->size == queue->capacity) {
        return false;
    }

    queue->buffer[queue->tail] = item;
    queue->tail = (queue->tail + 1) % queue->capacity;
    ++queue->size;
    return true;
}

/*
* Dequeues the first item in the queue, and writes it to the given pointer.
*
* Returns true on success, false on failure.
*/
bool queue_dequeue(Queue *queue, PageNumber *item) {
    // Check if queue is empty
    if (queue_is_empty(queue)) {
        return false;
    }

    // Retrieves item and updates head
    *item = queue->buffer[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    --queue->size;
    return true;
}

bool queue_is_empty(Queue *queue) {
    return queue->size == 0;
}
