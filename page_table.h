
#include <stdbool.h>
#include "mem_types.h"
#include "queue.h"

/*
 * Creates page table entries in the in the form of:
 * <FRAME_NUM_BITS frame_bits> <single present bit>
 */
inline PTE generate_pte(FrameNumber frame_number) {
    return (frame_number << 1) | 1;
}

inline FrameNumber pte_frame_num(PTE pte) {
    return pte >> 1;
}

// Unsets the present bit
inline FrameNumber pte_mark_absent(PTE pte) {
    return pte & ~1;
}

bool allocate_page_to_frame(PTE *page_table, bool *physical_mem, PTE page_number, FrameNumber *freed_frame);
PageNumber evict_page_with_fifo(PTE *page_table, bool *physical_mem, Queue *queue, PTE page_number, FrameNumber *freed_frame);
