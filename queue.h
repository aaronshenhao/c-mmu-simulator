#ifndef QUEUE_H
#define QUEUE_H

#include "mem_types.h"
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    PageNumber *buffer; // Buffer array
    size_t head; // Index of the first item
    size_t tail; // Index of the last item
    size_t size; // Number of current items
    size_t capacity; // Maximum items (buffer size)
} Queue;

Queue *queue_init(size_t capacity);
void queue_destroy(Queue *queue);
bool queue_enqueue(Queue *queue, PageNumber item);
bool queue_dequeue(Queue *queue, PageNumber *item);
bool queue_is_empty(Queue *queue);

#endif
