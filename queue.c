/*
* See queue.h for documentation.
*/

#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include "queue.h"
#include "mem_types.h"

Queue *queue_init(size_t capacity) {
    Queue *queue = (Queue *)calloc(1, sizeof(Queue));
    queue->buffer = (PageNumber *)calloc(1, sizeof(PageNumber)*capacity);
    queue->head = 0;
    queue->tail = 0;
    queue->size = 0;
    queue->capacity = capacity;

    return queue;
}

void queue_destroy(Queue *queue) {
    if (queue) {
        free(queue->buffer);
        free(queue);
    }
}

bool queue_enqueue(Queue *queue, PageNumber item) {
    // Check if there is space available
    if (queue->size == queue->capacity) {
        return false;
    }

    // Add item to tail, and calculate new tail (wrap around)
    queue->buffer[queue->tail] = item;
    queue->tail = (queue->tail + 1) % queue->capacity;

    // Update queue size
    ++queue->size;

    return true;
}

bool queue_dequeue(Queue *queue, PageNumber *item) {
    // Check if queue is empty
    if (queue_is_empty(queue)) {
        return false;
    }

    // Retrieve item and update head (wrap around)
    *item = queue->buffer[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;

    // Update queue size
    --queue->size;

    return true;
}

bool queue_is_empty(Queue *queue) {
    return queue->size == 0;
}
