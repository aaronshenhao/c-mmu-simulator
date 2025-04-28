/*
 * See mmu.h for documentation.
 */

#include "mmu.h"
#include "mem_defs.h"
#include "mem_types.h"
#include "page_table.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

MMU *mmu_init(bool with_queue, bool with_TLB) {
    // Initialize every element to 0 (pointers to NULL)
    MMU *mmu = (MMU *)calloc(1, sizeof(MMU));

    // Initialize queue
    if (with_queue) {
        mmu->page_queue = queue_init(N_PAGES);
    }

    // Initialize TLB (assumes MMU struct already zeroed)
    if (with_TLB) {
        mmu->tlb = tlb_init();

    }

    return mmu;
}

void mmu_destroy(MMU *mmu) {
    if (mmu) {
        queue_destroy(mmu->page_queue);
        tlb_destroy(mmu->tlb);
        free(mmu);
    }
}

void handle_page_fault(MMU *mmu, PageNumber page_number,
                       FrameNumber *frame_number) {
    PTE *page_table = mmu->page_table;
    bool *physical_mem = mmu->physical_mem;
    TLB *tlb = mmu->tlb;
    Queue *queue = mmu->page_queue;

    // a) Try to allocate a page into physical memory
    bool const page_allocated = allocate_page_to_frame(
        page_table, physical_mem, page_number, frame_number);

    // b) If no free frame, free one according to FIFO algorithm
    if (!page_allocated) {
        const PageNumber evicted_page = evict_page_with_fifo(
            page_table, physical_mem, queue, page_number, frame_number);

        if (tlb != NULL) {
            tlb_flush(tlb, evicted_page);
        }
    }

    // Add page number to FIFO queue
    if (queue) {
        queue_enqueue(queue, page_number);
    }
}

bool page_lookup(PTE *page_table, PageNumber page_number,
                 FrameNumber *frame_number) {
    PTE pte = page_table[page_number];

    if (is_page_fault(pte)) {
        return false;
    }

    *frame_number = pte_frame_num(pte);

    return true;
}

/*
 * Extracts the page number and offset.
 *
 *
 * Execution transcript:
 * logical-address=<laddress>,page-number=<pnumber>,offset=<poffset>
 */
void parse_address(LogicalAddr logical_addr, PageNumber *page_number,
                   Offset *offset) {
    // Get the page number and offset
    *page_number = calculate_laddr_page_num(logical_addr);
    *offset = calculate_offset(logical_addr);

    // Print execution transcript
    printf("logical-address=%d,page-number=%d,offset=%d\n", logical_addr,
           *page_number, *offset);
}
