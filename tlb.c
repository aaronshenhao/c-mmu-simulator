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
    bool tlb_hit = false;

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

            tlb_hit = true;
            break;
        }
    }

    return tlb_hit;
}

void tlb_update(TLB *tlb, PageNumber page_number, FrameNumber frame_number) {
    TLBEntry *tlb_entries = tlb->entries;
    TLBCounter *tlb_last_access = tlb->last_access;

    TLBIndex tlb_write_index;
    bool tlb_requires_lru_eviction = !tlb_find_spot(tlb, &tlb_write_index);
    uint32_t tlb_evicted_page = tlb_page_num(tlb_entries[tlb_write_index]);

    // Create TLB entry
    tlb_entries[tlb_write_index] = tlb_create_entry(page_number, frame_number);
    tlb_last_access[tlb_write_index] = tlb->counter;

    if (tlb_requires_lru_eviction) {
        printf("tlb-remove=%d,tlb-add=%d\n", tlb_evicted_page, page_number);
    } else {
        printf("tlb-remove=none,tlb-add=%d\n", page_number);
        ++tlb->size;
    }

}

bool tlb_flush(TLB *tlb, PageNumber page_to_evict) {
    TLBEntry *tlb_entries = tlb->entries;

    // Flush TLB entry corresponding to evicted page
    for (int i = 0; i < TLB_CAPACITY; i++) {
        uint32_t tlb_entry = tlb_entries[i];

        // If evicted page in TLB, flush it
        if (tlb_is_valid(tlb_entry) && (tlb_page_num(tlb_entry) == page_to_evict)) {
            tlb_entries[i] = 0;
            --tlb->size;

            // Print execution transcript
            printf("tlb-flush=%d,tlb-size=%lu\n", page_to_evict, tlb->size);
            return true;
        }
    }

    return false;
}

/**
* Identifies a free spot in the TLB. If there are none, returns
* the oldest candidate as defined by the LRU policy.
*/
bool tlb_find_spot(TLB *tlb, TLBIndex *index) {
    TLBEntry *tlb_entries = tlb->entries;
    TLBCounter *tlb_last_access = tlb->last_access;

    // Try to find a free spot in the TLB
    for (int i = 0; i < TLB_CAPACITY; ++i) {
        if (!tlb_is_valid(tlb_entries[i])) {
            *index = i;
            return true;
        }
    }

    // If no spots, find an index to evict according to LRU policy
    TLBIndex oldest_index = 0;
    unsigned long oldest_accessed = tlb_last_access[0];

    for (int i = 1; i < TLB_CAPACITY; i++) {
        if (tlb_last_access[i] < oldest_accessed) {
            oldest_accessed = tlb_last_access[i];
            oldest_index = i;
        }
    }

    *index = oldest_index;
    return false;
}
