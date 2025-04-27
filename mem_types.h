#ifndef MEM_TYPES_H
#define MEM_TYPES_H

#include <stdint.h>
#include <stdbool.h>

// Address types
typedef uint32_t LogicalAddr;
typedef uint32_t PhysicalAddr;

// Page and frame numbers
typedef uint32_t PageNumber;
typedef uint32_t FrameNumber;
typedef uint32_t Offset;

// Page table types
typedef uint32_t PTE;

// TLB types
typedef uint32_t TLBEntry;
typedef unsigned long TLBCounter;

#endif
