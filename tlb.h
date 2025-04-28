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

bool tlb_lookup(TLB *tlb, PageNumber page_number, FrameNumber *frame_number);
bool tlb_flush(TLB *tlb, PageNumber page_to_evict, TLBEntry *flushed_index);
