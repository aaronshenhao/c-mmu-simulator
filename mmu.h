#include <stdbool.h>
#include "mem_defs.h"
#include "mem_types.h"
#include "tlb.h"
#include "queue.h"

typedef struct {
    PTE page_table[N_PAGES];
    bool physical_mem[N_FRAMES];
    Queue *page_queue;
    TLB *tlb;
} MMU;

bool handle_page_fault(
    PTE *page_table,
    bool *physical_mem,
    PageNumber page_number,
    Queue *queue,
    FrameNumber *frame_number,
    PageNumber *evicted_page
);
