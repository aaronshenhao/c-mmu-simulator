#include <stdbool.h>
#include "mem_defs.h"
#include "mem_types.h"
#include "tlb.h"
#include "queue.h"

typedef struct {
    PTE page_table[N_PAGES];
    bool physical_mem[N_FRAMES];
    Queue *page_queue;
    TLB *tlb;
} MMU;

bool handle_page_fault(
    PTE *page_table,
    bool *physical_mem,
    PageNumber page_number,
    Queue *queue,
    FrameNumber *frame_number,
    PageNumber *evicted_page
);

/**
 * Looks up the page in the page table.
 *
 * @param[in]  page_table   A pointer to the page table.
 * @param[in]  page_number  The page number to look up.
 * @param[out] frame_number The frame number corresponding to the page_number (if found).
 *
 * @return true if page is found, otherwise false (page fault).
 */
bool page_lookup(PTE *page_table, PageNumber page_number, FrameNumber *frame_number);

/**
 * Calculates the physical address from the frame number and offset.
 *
 * @param[in] frame number  The frame number.
 * @param[in] offset        The offset
 *
 * @returns The physical address.
 */
inline PhysicalAddr calculate_physical_address(FrameNumber frame_number,
                                               Offset offset) {
    return frame_number << OFFSET_BITS | offset;
}

/*
 * Returns true for a page fault, false otherwise.
 *
 * A page fault occurs if the page is not present in the
 * physical memory (present bit set to 0).
 */
inline bool is_page_fault(PTE pte) {
    return (pte & 1) == 0;    
}
