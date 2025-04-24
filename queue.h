#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint32_t QueueItem;

typedef struct {
    QueueItem *buffer; // Buffer array
    size_t head; // Index of the first item
    size_t tail; // Index of the last item
    size_t size; // Number of current items
    size_t capacity; // Maximum items (buffer size)
} Queue;

bool queue_init(Queue *queue, QueueItem *buffer, size_t capacity);
bool queue_enqueue(Queue *queue, QueueItem item);
bool queue_dequeue(Queue *queue, QueueItem *item);
bool queue_is_empty(Queue *queue);

