#include "mem_types.h"
#include "tlb.h"
#include <stdbool.h>

bool tlb_lookup(TLB *tlb, PageNumber page_number, FrameNumber *frame_number) {
    TLBEntry *tlb_entries = tlb->entries;
    TLBCounter *tlb_last_access = tlb->last_access;
    TLBCounter *tlb_counter = &(tlb->counter);
    bool tlb_hit = false;

    // Update TLB counter prior to TLB operations
    *tlb_counter = *tlb_counter + 1;

    // 2. Look for TLB entry
    int tlb_size = 0;
    for (int i = 0; i < TLB_CAPACITY; i++) {
        TLBEntry tlb_entry = tlb_entries[i];

        // Check if TLB entry is set
        if ((tlb_entry & 1) == 0) {
            continue;
        }

        // For updating size of TLB
        ++tlb_size;

        // Optional: Mask unused bits (if dirty bits possible)
        const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
        tlb_entry = tlb_entry & ((1 << masked_bits) - 1);

        const uint32_t tlb_page_num = tlb_entry >> (FRAME_NUM_BITS + 1);

        // TLB hit
        if (tlb_page_num == page_number) {
            *frame_number = (tlb_entry >> 1) & ((1 << FRAME_NUM_BITS) - 1);

            // Update TLB
            tlb_last_access[i] = *tlb_counter;

            tlb_hit = true;

            break;
        }
    }

    // Set the TLB size
    tlb->size = tlb_size;

    return tlb_hit;

}
