#include "mem_defs.h"
#include "mem_types.h"

typedef struct {
    TLBEntry entries[TLB_SIZE];
    TLBCounter last_access[TLB_SIZE];
    TLBCounter counter;
} TLB;
