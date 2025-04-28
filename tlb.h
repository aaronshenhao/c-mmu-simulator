#ifndef TLB_H
#define TLB_H

#include <stddef.h>
#include <stdbool.h>

#include "mem_defs.h"
#include "mem_types.h"

/**
 * Data structure for the Translation Lookaside Buffer (TLB).
 * It is defined as follows:
 * - entries: an array of TLB_CAPACITY number of TLBEntry items
 * - last_access: an array indicating when the entry was last accessed
 *   (default: 0).
 * - counter: A counter that automatically increments by 1 each memory read
 *   cycle (default: 0).
 * - size: The current number of entries in the TLB.
 *
 * TLB entries are defined as follows:
 * - First bit: Valid flag (1 if in use, 0 if not)
 * - Frame number bits (num bits: FRAME_NUM_BITS)
 * - Page number bits (num bits: PAGE_NUM_BITS)
 *
 * | unused bits | page number bits | frame number bits | valid bit |
 * 
 * Make sure TLBEntry bits => PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
 */
typedef struct {
    TLBEntry entries[TLB_CAPACITY];
    TLBCounter last_access[TLB_CAPACITY];
    TLBCounter counter;
    size_t size;
} TLB;

/**
 * Initializes the TLB. Capacity is determined from TLB_CAPACITY
 * in mem_defs.
 *
 * tlb_destroy should be called before exit.
 *
 * @return A pointer to the newly initialized TLB.
 */
TLB *tlb_init();

/**
 * Destroys the TLB and frees memory.
 *
 * @param tlb[in] The TLB to destroy.
 *
 */
void tlb_destroy(TLB *tlb);

/**
 * Looks up the page number in the TLB. Updates the last accessed 
 * time of an entry in the case of a TLB hit.
 *
 * @param tlb[in]           A pointer to the TLB.
 * @param page_number[in]   The page number to search for.
 * @param frame_number[out] The frame number corresponding to the TLB hit.
 *
 * @return true for TLB hit, false for TLB miss.
 */
bool tlb_lookup(TLB *tlb, PageNumber page_number, FrameNumber *frame_number);

/**
 * Adds the entry to the TLB after a TLB miss. If TLB is full, will 
 * free a spot via the LRU policy.
 *
 * @param tlb[in]           A pointer to the TLB.
 * @param page_number[in]   The page number to add to the TLB.
 * @param frame_number[out] The frame number corresponding to the page number.
 */
void tlb_update(TLB *tlb, PageNumber page_number, FrameNumber frame_number);

/**
 * Flushes the page from the TLB. Typically called after the page eviction
 * algorithm.
 *
 * @param tlb[in]           A pointer to the TLB.
 * @param page_to_evict[in] The page to evict from the TLB. 
 * @return true if found the page is in TLB, otherwise false.
 */
bool tlb_flush(TLB *tlb, PageNumber page_to_evict);

bool tlb_find_spot(TLB *tlb, TLBIndex *index);


/**
 * Create a TLB entry, given the page number and frame number.
 *
 * @param page_number[in]   The page number.
 * @param frame_number[out] The frame number corresponding to the page number.
 * @return The generated TLB entry.
 */
inline TLBEntry tlb_create_entry(PageNumber page_number, FrameNumber frame_number) {
    return (page_number << (FRAME_NUM_BITS + 1)) | (frame_number << 1) | 1;
}

/**
 * Extracts the page number from a TLB entry.
 *
 * @param[in] tlb_entry The TLB entry.
 * @return The page number.
 */
inline PageNumber tlb_page_num(TLBEntry tlb_entry) {
    // Optional: Mask unused bits (if dirty bits possible)
    const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
    tlb_entry = tlb_entry & ((1 << masked_bits) - 1);

    return tlb_entry >> (FRAME_NUM_BITS + 1);
}

/**
 * Extracts the frame number from a TLB entry.
 *
 * @param[in] tlb_entry The TLB entry.
 * @return The frame number.
 */
inline PageNumber tlb_frame_num(TLBEntry tlb_entry) {
    return (tlb_entry >> 1) & ((1 << FRAME_NUM_BITS) - 1);
}


/**
 * Checks if a TLB entry is valid (has valid bit set).
 *
 * @param[in] tlb_entry The TLB entry.
 * @return True if valid, false if invalid.
 */
inline bool tlb_is_valid(TLBEntry tlb_entry) {
    return tlb_entry & 1;
}

#endif
