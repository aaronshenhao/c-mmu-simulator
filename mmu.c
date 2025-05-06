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
    TLB *tlb = mmu->tlb;
    Queue *queue = mmu->page_queue;

    // a) Try to allocate a page into physical memory
    bool const page_allocated = allocate_page_to_frame(mmu, page_number, frame_number);

    // b) If no free frame, free one according to FIFO algorithm
    if (!page_allocated) {
        const PageNumber evicted_page = evict_page_with_fifo(mmu, page_number, frame_number);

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
    printf("logical-address=%u,page-number=%u,offset=%u\n", logical_addr,
           *page_number, *offset);
}

void translate_address(MMU *mmu, LogicalAddr logical_addr) {
    PTE *page_table = mmu->page_table;
    TLB *tlb = mmu->tlb;
    PageNumber page_number;
    Offset offset;
    FrameNumber frame_number = -1;

    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // 2. Look for valid entry in TLB
    if (tlb) {
        if (tlb_lookup(tlb, page_number, &frame_number)) {
            const PhysicalAddr physical_addr = calculate_physical_address(frame_number, offset);

            printf("tlb-hit=%u,page-number=%u,frame=%u,physical-address=%u\n",
                    1, page_number, frame_number, physical_addr);
            return;
        } else {
            printf("tlb-hit=%u,page-number=%u,frame=none,physical-address=none\n", 0,
                page_number);
        }
    }


    // 3. Look up page entry
    const bool page_fault = !page_lookup(page_table, page_number, &frame_number);


    // 4. Handle page fault
    if (page_fault) {
        handle_page_fault(mmu, page_number, &frame_number);
    }

    // 5. Update TLB according to LRU policy
    if (tlb) {
        tlb_update(tlb, page_number, frame_number);
    }

    // 6. Print execution transcript
    const PhysicalAddr physical_addr = calculate_physical_address(frame_number, offset);

    printf("page-number=%u,page-fault=%u,frame-number=%u,physical-address=%u\n",
           page_number, page_fault, frame_number, physical_addr);
}
