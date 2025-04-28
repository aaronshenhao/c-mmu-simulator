#include <limits.h>

// MMU variables
#define N_PAGES 1024
#define N_FRAMES 256
#define TLB_CAPACITY 32

// PTE and address variables (make sure can fit into 32 bits)
#define OFFSET_BITS 12
#define PAGE_NUM_BITS 10

// TLB variables
#define FRAME_NUM_BITS PAGE_NUM_BITS
// Should correspond to TLBCounter's type
#define TLB_COUNTER_MAX ULONG_MAX

// For IO (large enough to fit >64 bit address sizes)
#define MAX_LINE_LENGTH 32

#define BITS_PER_BYTE 8
