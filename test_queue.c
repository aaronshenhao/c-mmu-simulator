#include "mem_types.h"
#include "queue.h"
#include <stdio.h>
#include <stdlib.h>

void print_queue(Queue *queue);

int main() {
    printf("Entered main.\n");
    // Create a new queue
    Queue queue;
    PageNumber buffer[5];

    printf("Tring to initialize.\n");
    queue_init(&queue, buffer, 5);

    // Insert some items
    printf("Starting enqueue.\n");
    queue_enqueue(&queue, 1);
    queue_enqueue(&queue, 2);
    queue_enqueue(&queue, 3);
    queue_enqueue(&queue, 4);
    queue_enqueue(&queue, 5);
    queue_enqueue(&queue, 6);
    print_queue(&queue);

    PageNumber item;
    queue_dequeue(&queue, &item);
    queue_enqueue(&queue, 7);
    print_queue(&queue);
    queue_enqueue(&queue, 8);
    queue_enqueue(&queue, 8);
    print_queue(&queue);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    print_queue(&queue);
    queue_enqueue(&queue, 9);
    queue_enqueue(&queue, 10);
    queue_enqueue(&queue, 11);
    queue_enqueue(&queue, 12);
    print_queue(&queue);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    queue_dequeue(&queue, &item);
    printf("Last dequeued value: %d\n", item);
    queue_enqueue(&queue, 13);
    queue_enqueue(&queue, 14);
    print_queue(&queue);

}

void print_queue(Queue *queue) {
    printf("Current queue:\n");
    for (size_t i = 0; i < queue->capacity; i++) {
        printf("%d ", queue->buffer[i]);
    }
    printf("\n");
}
