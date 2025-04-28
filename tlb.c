/*
 * See tlb.h for documentation.
 */

#include "mem_types.h"
#include "tlb.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

TLB *tlb_init() {
    TLB *tlb = (TLB *)calloc(1, sizeof(TLB));

    return tlb;
}

void tlb_destroy(TLB *tlb) {
    if (tlb) {
        free(tlb);
    }
}

bool tlb_lookup(TLB *tlb, PageNumber page_number, FrameNumber *frame_number) {
    TLBEntry *tlb_entries = tlb->entries;
    TLBCounter *tlb_last_access = tlb->last_access;
    TLBCounter *tlb_counter = &(tlb->counter);

    // Update TLB counter prior to TLB operations
    *tlb_counter = *tlb_counter + 1;

    // 2. Look for TLB entry
    for (int i = 0; i < TLB_CAPACITY; i++) {
        TLBEntry tlb_entry = tlb_entries[i];

        // TLB hit
        if (tlb_is_valid(tlb_entry) && (tlb_page_num(tlb_entry) == page_number)) {
            *frame_number = tlb_frame_num(tlb_entry);

            // Update TLB
            tlb_last_access[i] = *tlb_counter;

            return true;
        }
    }

    return false;
}

void tlb_update(TLB *tlb, PageNumber page_number, FrameNumber frame_number) {
    // Try to allocate to TLB first
    const bool entry_allocated = tlb_allocate(tlb, page_number, frame_number);

    // If cannot allocate (TLB full), run LRU eviction and allocate
    if (!entry_allocated) {
        tlb_evict_and_allocate(tlb, page_number, frame_number);
    }
}

bool tlb_flush(TLB *tlb, PageNumber page_to_evict) {
    TLBEntry *tlb_entries = tlb->entries;

    // Flush TLB entry corresponding to evicted page
    for (int i = 0; i < TLB_CAPACITY; i++) {
        uint32_t tlb_entry = tlb_entries[i];

        // If evicted page in TLB, flush it
        if (tlb_is_valid(tlb_entry) && (tlb_page_num(tlb_entry) == page_to_evict)) {
            tlb_remove(tlb, i);

            // Print execution transcript
            printf("tlb-flush=%d,tlb-size=%lu\n", page_to_evict, tlb->size);
            return true;
        }
    }

    return false;
}

bool tlb_allocate(TLB *tlb, PageNumber page_number, FrameNumber frame_number) {
    TLBEntry *tlb_entries = tlb->entries;

    // Try to find a free spot in the TLB
    for (int i = 0; i < TLB_CAPACITY; ++i) {
        if (!tlb_is_valid(tlb_entries[i])) {
            tlb_write(tlb, i, page_number, frame_number);

            // Print the execution transcript
            printf("tlb-remove=none,tlb-add=%d\n", page_number);
            return true;
        }
    }

    return false;
}

void tlb_evict_and_allocate(TLB *tlb, PageNumber page_number, FrameNumber frame_number) {
    TLBCounter *tlb_last_access = tlb->last_access;

    TLBIndex oldest_index = 0;
    unsigned long oldest_accessed = tlb_last_access[0];

    // Find the oldest entry
    for (int i = 1; i < TLB_CAPACITY; i++) {
        if (tlb_last_access[i] < oldest_accessed) {
            oldest_accessed = tlb_last_access[i];
            oldest_index = i;
        }
    }

    // Overwrite the oldest entry
    PageNumber evicted_page = tlb_page_num(tlb->entries[oldest_index]);
    tlb_write(tlb, oldest_index, page_number, frame_number);

    // Print the execution transcript
    printf("tlb-remove=%d,tlb-add=%d\n", evicted_page, page_number);
}

void tlb_write(TLB *tlb, TLBIndex write_idx, PageNumber page_number, FrameNumber frame_number) {
    TLBEntry old_entry = tlb->entries[write_idx];
    tlb->entries[write_idx] = tlb_create_entry(page_number, frame_number);
    tlb->last_access[write_idx] = tlb->counter;

    if (!tlb_is_valid(old_entry)) {
        ++tlb->size;
    }
}

void tlb_remove(TLB *tlb, TLBIndex del_idx) {
    // Set valid bit to 0
    tlb->entries[del_idx] = 0;
    --tlb->size;
}
