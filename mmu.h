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

/**
 *
 * @return true if page is found, otherwise false (page fault).
 */
bool page_lookup(PTE *page_table, PageNumber page_number, FrameNumber *frame_number);

/*
 * Returns true for a page fault, false otherwise.
 *
 * A page fault occurs if the page is not present in the
 * physical memory (present bit set to 0).
 */
inline bool is_page_fault(PTE pte) {
    return (pte & 1) == 0;    
}
