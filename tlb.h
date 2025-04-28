#include <stddef.h>
#include <stdbool.h>

#include "mem_defs.h"
#include "mem_types.h"

typedef struct {
    TLBEntry entries[TLB_CAPACITY];
    TLBCounter last_access[TLB_CAPACITY];
    TLBCounter counter;
    size_t size;
} TLB;

TLB *tlb_init();
void tlb_destroy(TLB *tlb);
bool tlb_lookup(TLB *tlb, PageNumber page_number, FrameNumber *frame_number);
void tlb_update(TLB *tlb, PageNumber page_number, FrameNumber frame_number);
bool tlb_flush(TLB *tlb, PageNumber page_to_evict);
bool tlb_find_spot(TLB *tlb, TLBIndex *index);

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

