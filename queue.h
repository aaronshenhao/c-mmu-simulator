/*
* Defines a simple fixed-size queue that stores PageTable values,
* suitable for 32 bit addresses.
*
* A minimal circular buffer implementation for the FIFO page eviction
* algorithm.
*/

#ifndef QUEUE_H
#define QUEUE_H

#include "mem_types.h"
#include <stddef.h>
#include <stdbool.h>

/**
 * The buffer array can contain `capacity` items at most.
 * 
 * - `head` points towards the first item.
 * - `tail` points towards the next write location
 * - `size` indicates the current number of items
 * - `capacity` is the maximum items the queue can hold
 *   (corresponding to the buffer size)
 */
typedef struct {
    PageNumber *buffer;
    size_t head;
    size_t tail;
    size_t size;
    size_t capacity;
} Queue;


/**
 * Initializes a fixed-size page queue with the specified capacity.
 *
 * Call queue_destroy to free up memory.
 *
 * @param[in] capacity The maximum capacity of the queue.
 * @returns Pointer to the new queue.
 */
Queue *queue_init(size_t capacity);

/**
 * Destroys the given queue to free up memory.
 *
 * @param[in] queue The queue.
 */
void queue_destroy(Queue *queue);


/**
 * Adds the item at the end of the queue.
 *
 * @param[in,out] queue A pointer to the queue to be modified.
 * @param[in]     item  The item to queue. 
 * @return True if successful, false otherwise.
 */
bool queue_enqueue(Queue *queue, PageNumber item);

/**
 * Dequeues the item at the front of the queue.
 *
 * @param[in,out] queue A pointer to the queue to be modified.
 * @param[out]     item  The item that was dequeued.
 * @return True if successful, false otherwise.
 */
bool queue_dequeue(Queue *queue, PageNumber *item);

/**
 * Checks if a queue is empty.
 *
 * @param[in] queue The queue to check.
 */
bool queue_is_empty(Queue *queue);

#endif
