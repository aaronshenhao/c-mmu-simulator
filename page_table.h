#include <stdbool.h>
#include "mem_types.h"
#include "queue.h"

/*
 * Creates a page table entry, given the frame number.
 *
 * @param frame_number[in] The frame number corresponding to the page entry.
 */
inline PTE generate_pte(FrameNumber frame_number) {
    return (frame_number << 1) | 1;
}

/*
 * Extracts the frame number from the page table entry.
 *
 * @param pte[in] The page table entry.
 * @return The frame number.
 */
inline FrameNumber pte_frame_num(PTE pte) {
    return pte >> 1;
}

/*
 * @return The page table entry with the present bit set to absent.
 */
inline FrameNumber pte_mark_absent(PTE pte) {
    return pte & ~1;
}

/*
 * Tries to allocate a page into the first free frame in physical memory.
 *
 * If successful, will set the freed_frame pointer to the value of the freed frame.
 *
 * @return True if successful, false if no free frames.
 */
bool allocate_page_to_frame(PTE *page_table, bool *physical_mem, PTE page_number, FrameNumber *freed_frame);

/**
 * Evicts a page from the page table, using the provided FIFO queue, then returns it. Also sets the
 * freed_frame pointer to point to the corresponding frame of the evicted page.
 *
 * @returns The evicted page number
 */
PageNumber evict_page_with_fifo(PTE *page_table, bool *physical_mem, Queue *queue, PTE page_number, FrameNumber *freed_frame);
