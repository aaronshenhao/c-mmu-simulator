#ifndef MMU_H
#define MMU_H

#include <stdbool.h>
#include "mem_defs.h"
#include "mem_types.h"
#include "tlb.h"
#include "queue.h"

#define LOGICAL_ADDR_MASK ((1 << (PAGE_NUM_BITS + OFFSET_BITS)) - 1)
#define OFFSET_MASK ((1 << OFFSET_BITS) - 1)

/**
 * A struct that represents the memory management unit.
 *
 * Contains optional references to a page queue (used by FIFO eviction algorithm)
 * or TLB.
 *
 * The page table consists of page table entries, while the physical memory only
 * checks whether or not the frame has been allocated.
 */
typedef struct {
    PTE page_table[N_PAGES];
    bool physical_mem[N_FRAMES];
    Queue *page_queue;
    TLB *tlb;
} MMU;

/**
 * Initializes the MMU with a queue for page eviction,
 * or TLB to simulate TLB lookups.
 *
 * @param with_queue[in] A bool specifying whether to initialize a page queue.
 * @param with_tlb[in]   A bool specifying whether to initialize a TLB.
 */
MMU *mmu_init(bool with_queue, bool with_tlb);

/**
 * Destroys the MMU and frees memory.
 *
 * @param[in] mmu A pointer to the MMU.
 */
void mmu_destroy(MMU *mmu);

/**
 * Handles a page fault by inserting the page into a free frame,
 * or frees a frame according to the FIFO page eviction algorithm
 * before adding it.
 *
 * @param[in]  mmu          A pointer to the MMU.
 * @param[in]  page_number  The page number.
 * @param[out] frame_number The frame number that the page was allocated to.
 */
void handle_page_fault(
    MMU *mmu,
    PageNumber page_number,
    FrameNumber *frame_number
);

/**
 * Translate a logical address to a physical one, allocating pages into
 * memory as required (simulated).
 *
 * If the MMU has a queue defined, will use a FIFO page eviction algorithm
 * while maintaining a queue of recently added pages.
 *
 * If the MMU has a TLB defined, will use it to maintain a table of most
 * recently used pages.
 *
 * @param[in]  mmu          A pointer to the MMU.
 * @param[in]  page_number  The page number.
 */
void translate_address(MMU *mmu, LogicalAddr logical_addr);

/**
 * Decomposes a logical address into the page number and offset.
 *
 * @param[in]  logical_addr The logical address.
 * @param[out] page_number  A pointer to the page number.
 * @param[out] offset       A pointer to the offset.
 */
void parse_address(LogicalAddr logical_addr, PageNumber *page_number, Offset *offset);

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

inline Offset calculate_offset(LogicalAddr logical_addr) {
    return logical_addr & OFFSET_MASK;
}

inline PageNumber calculate_laddr_page_num(LogicalAddr logical_addr) {
    return (logical_addr & LOGICAL_ADDR_MASK) >> OFFSET_BITS;
}

#endif
