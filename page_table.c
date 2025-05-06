#include <stdio.h>
#include "page_table.h"
#include "mem_defs.h"
#include "mem_types.h"

bool allocate_page_to_frame(MMU *mmu, PTE page_number, FrameNumber *freed_frame) {
    bool *physical_mem = mmu->physical_mem;
    PTE *page_table = mmu->page_table;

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

PageNumber evict_page_with_fifo(MMU *mmu, PTE page_number, FrameNumber *freed_frame) {
    PTE *page_table = mmu->page_table;
    
    // Evict oldest page
    PTE evicted_page;
    queue_dequeue(mmu->page_queue, &evicted_page);

    // Create new PTE and update page table (toggle present bit on evicted page)
    const PTE pte = page_table[evicted_page];
    page_table[evicted_page] = pte_mark_absent(pte);
    page_table[page_number] = pte;

    // Set the frame number
    *freed_frame = pte_frame_num(pte);

    // Print eviction execution transcript
    printf("evicted-page=%u,freed-frame=%u\n", evicted_page, *freed_frame);

    return evicted_page;
}
