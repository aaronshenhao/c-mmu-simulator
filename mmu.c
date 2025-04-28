#include "mmu.h"
#include "page_table.h"

bool handle_page_fault(
    PTE *page_table,
    bool *physical_mem,
    PageNumber page_number,
    Queue *queue,
    FrameNumber *frame_number,
    PageNumber *evicted_page
) {
    bool const page_allocated = allocate_page_to_frame(page_table, physical_mem, page_number, frame_number);

    // a) Try to allocate a page into physical memory
    // b) If no free frame, free one according to FIFO algorithm
    if (!page_allocated) {
        *evicted_page = evict_page_with_fifo(page_table, physical_mem, queue, page_number, frame_number);
    }

    // Add page number to FIFO queue
    queue_enqueue(queue, page_number);

    return !page_allocated;
}

bool page_lookup(PTE *page_table, PageNumber page_number, FrameNumber *frame_number) {
    PTE pte = page_table[page_number];
    
    if (is_page_fault(pte)) {
        return false;
    }

    *frame_number = pte_frame_num(pte);

    return true;
}
