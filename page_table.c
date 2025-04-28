#include <stdio.h>
#include "mem_defs.h"
#include "mem_types.h"
#include "page_table.h"

/*
 * Tries to allocate a page into the first free frame in physical memory.
 *
 * If successful, will set the freed_frame pointer to the value of the freed frame.
 *
 * @return True if successful, false if no free frames.
 */
bool allocate_page_to_frame(PTE *page_table, bool *physical_mem, PTE page_number, FrameNumber *freed_frame) {
    for (int i = 0; i < N_FRAMES; i++) {
        if (!physical_mem[i]) {
            // Allocate the page into physical memory
            physical_mem[i] = true;

            // Update the page table and PTE
            page_table[page_number] = generate_pte(i);

            *freed_frame = i;
            return true;
        }
    }
    return false;
}

/**
 * Evicts a page from the page table, using the provided FIFO queue, then returns it. Also sets the
 * freed_frame pointer to point to the corresponding frame of the evicted page.
 *
 * @returns The evicted page number
 */
PageNumber evict_page_with_fifo(PTE *page_table, bool *physical_mem, Queue *queue, PTE page_number, FrameNumber *freed_frame) {
    // Evict oldest page
    PTE evicted_page;
    queue_dequeue(queue, &evicted_page);

    // Create new PTE and update page table (toggle present bit on evicted page)
    const PTE pte = page_table[evicted_page];
    page_table[evicted_page] = pte_mark_absent(pte);
    page_table[page_number] = pte;

    // Set the frame number
    *freed_frame = pte_frame_num(pte);

    // Print eviction execution transcript
    printf("evicted-page=%d,freed-frame=%d\n", evicted_page, *freed_frame);

    return evicted_page;
}
