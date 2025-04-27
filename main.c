#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#include "queue.h"

#ifndef NDEBUG
#   define DEBUG(format, ...) fprintf(stderr, format, ## __VA_ARGS__)
#else
#   define DEBUG(format, ...)
#endif

// MMU variables
#define N_PAGES 1024
#define N_FRAMES 256
#define TLB_SIZE 32

// PTE variables (make sure can fit into 32 bits)
#define OFFSET_BITS 12
#define PAGE_NUM_BITS 10

// TLB variables
#define FRAME_NUM_BITS PAGE_NUM_BITS
// Should correspond to TLBCounter's type
#define TLB_COUNTER_MAX ULONG_MAX

// For IO (large enough to fit >64 bit address sizes)
#define MAX_LINE_LENGTH 32

#define BITS_PER_BYTE 8

// TODO: Debug statements + stderr
// TODO: % in filename edge case , file/fgets error handling

typedef uint32_t LogicalAddr;
typedef uint32_t PageNumber;
typedef uint32_t FrameNumber;
typedef uint32_t Offset;

typedef uint32_t PTE;
typedef uint32_t TLBEntry;
typedef unsigned long TLBCounter;

typedef struct {
    TLBEntry entries[TLB_SIZE];
    TLBCounter last_access[TLB_SIZE];
    TLBCounter counter;
} TLB;

typedef struct {
    PTE page_table[N_PAGES];
    bool physical_mem[N_FRAMES];
    Queue *page_queue;
    TLB *tlb;
} MMU;

void parse_address(uint32_t logical_addr, uint32_t* page_number, uint32_t* offset);
void do_task_1(LogicalAddr logical_addr, MMU *mmu);
void translate_address(LogicalAddr logical_addr, MMU *mmu);
void translate_address2(LogicalAddr logical_addr, MMU *mmu);
void translate_address3(LogicalAddr logical_addr, MMU *mmu);

int main(int argc, char* argv[]) {

    // Parse arguments
    // -f: filename
    // -t: task type {task1, task2, ..., task4}
    int opt;
    char *filename = NULL;
    char *task = NULL;

    while ((opt = getopt(argc, argv, ":f:t:")) != -1) {
        switch (opt) {
            case 'f':
                filename = optarg;
                DEBUG("Filename provided: %s\n", optarg);
                break;
            case 't':
                task = optarg;
                DEBUG("Selected task: %s\n", optarg);
                break;
            // Exit program with error (-1 return value)
            case ':':
                fprintf(stderr, "Required option -%c was not provided.\n", optopt);
                return 1;
            case '?':
                fprintf(stderr, "Unknown option: -%c\n", opt);
                return 1;
        }
    }

    // Check for required arguments
    if (filename == NULL) {
        fprintf(stderr, "Error: Option -f (filename) required but not provided.\n");
        return 1;
    }

    if (task == NULL) {
        fprintf(stderr, "Error: Option -t (task name) required but not provided.\n");
        return 1;
    }

    // Read the file
    FILE *fp = fopen(filename, "r");

    // Check for errors
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not read %s file.\n", filename);
        return 1;
    }


    // For reading
    int line_num = 0;
    char buffer[MAX_LINE_LENGTH];
    char *end_ptr; // Used by strtol

    // Initialize MMU
    // TODO: Separate out into init function
    // Set page table present bit to 0, physical mem entries to false
    MMU mmu = {0};
    TLB tlb = {0};
    Queue page_queue;
    
    mmu.page_queue = &page_queue;
    mmu.tlb = &tlb;
    

    // Initialize TLB and Queue
    QueueItem queue_buffer[N_FRAMES];
    queue_init(mmu.page_queue, queue_buffer, N_FRAMES);

    // Initialize TLB (assumes MMU struct already zeroed)
    for (int i = 0; i < TLB_SIZE; i++) {
        mmu.tlb->last_access[i] = TLB_COUNTER_MAX;
    }

    void (*task_func)(LogicalAddr logical_addr, MMU *mmu);

    if (strcmp(task, "task1") == 0) {
        task_func = do_task_1;
    } else if (strcmp(task, "task2") == 0) {
        task_func = translate_address2;
    } else if (strcmp(task, "task3") == 0) {
        task_func = translate_address2;
    } else if (strcmp(task, "task4") == 0) {
        task_func = translate_address3;
    } else {
        fprintf(stderr, "Task %s is not recognized.\n", task);
        return 1;
    }

    // Read the file line by line
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        line_num++;

        // TODO: Check for blank, malformed or negative inputs
        // Edge cases: negative inputs, non-digits, blank input, line longer than MAX_LINE_LENGTH
        // stroul size 

        // Convert line to long number
        const uint32_t logical_addr = strtoul(buffer, &end_ptr, 10);

        // Check if conversion was successful
        if (errno == ERANGE) {
            fprintf(stderr, "Address %s on line %d is out of range.\n", buffer, line_num);
            return 1;
        }

        DEBUG("%d: %u\n", line_num, logical_addr);

        task_func(logical_addr, &mmu);
    }

    fclose(fp);
    
    return 0;
}

/*
* Extracts the page number and offset.
*
* Execution transcript:
* logical-address=<laddress>,page-number=<pnumber>,offset=<poffset>
*/
void parse_address(LogicalAddr logical_addr, PageNumber *page_number, Offset *offset) {
    // Mask the unused bits
    const LogicalAddr masked_bits = OFFSET_BITS + PAGE_NUM_BITS;
    const LogicalAddr masked_addr = logical_addr & ((1 << masked_bits) - 1);

    // Get the page number and offset
    *page_number = masked_addr >> OFFSET_BITS;
    *offset = masked_addr & ((1 << OFFSET_BITS) - 1);

    // Print execution transcript
    printf("logical-address=%d,page-number=%d,offset=%d\n", logical_addr, *page_number, *offset);
}


void do_task_1(LogicalAddr logical_addr, MMU *mmu) {
    PageNumber page_number;
    Offset offset;
    parse_address(logical_addr, &page_number, &offset);
}

/*
* Converts the logical address to a physical address. Allocates frames as required.
*
* Execution transcript:
* page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
*/
void translate_address(LogicalAddr logical_addr, MMU *mmu) {
    PTE *page_table = mmu->page_table;
    bool *physical_mem = mmu->physical_mem;
    uint32_t page_number;
    uint32_t offset;

    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // 2. Identify the relevant page table entry
    uint32_t pte = page_table[page_number];
    
    // 3. Check for page fault
    const bool page_fault = ((pte & 1) == 0);

    // If page fault, allocate page to free frame and update page table entry
    if (page_fault) {
        for (int i = 0; i < N_FRAMES; i++) {
            if (!physical_mem[i]) {
                // Allocate the page into physical memory
                physical_mem[i] = true;

                // Update the page table
                pte = (i << 1) | 1;
                page_table[page_number] = pte;

                DEBUG("Frame %d allocated.\n", i);
                break;
            }
        }
    }
    
    // 4. Calculate frame number and physical address
    const uint32_t frame_num = pte >> 1;
    const uint32_t physical_addr = frame_num << OFFSET_BITS | offset;
    
    // 5. Print execution transcript
    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
           page_number, page_fault, frame_num, physical_addr);

}

/*
* Converts the logical address to a physical address. Allocates frames as required.
*
* Execution transcript:
* evicted-page=<epage>,freed-frame=<fframe>
* page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
*/
void translate_address2(LogicalAddr logical_addr, MMU *mmu) {
    PTE *page_table = mmu->page_table;
    bool *physical_mem = mmu->physical_mem;
    Queue *queue = mmu->page_queue;
    uint32_t page_number;
    uint32_t offset;

    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // 2. Identify the relevant page table entry
    uint32_t pte = page_table[page_number];
    
    // 3. Check for page fault
    const bool page_fault = ((pte & 1) == 0);

    // a) If page fault, allocate page to free frame and update page table entry
    if (page_fault) {
        bool free_frame = false;

        for (int i = 0; i < N_FRAMES; i++) {
            if (!physical_mem[i]) {
                // Allocate the page into physical memory
                physical_mem[i] = true;

                // Update the page table and PTE
                pte = (i << 1) | 1;
                page_table[page_number] = pte;

                // Add page number to FIFO queue
                queue_enqueue(queue, page_number);

                free_frame = true;
                DEBUG("Frame %d allocated.\n", i);
                break;
            }
        }

        // b) Free a frame according to FIFO algorithm
        if (!free_frame) {
            // Evict oldest page
            QueueItem evicted_page;
            queue_dequeue(queue, &evicted_page);

            // Create new PTE and update page table (toggle present bit on eviected page)
            pte = page_table[evicted_page];
            page_table[evicted_page] = pte & 0;
            page_table[page_number] = pte;

            // Add page number to FIFO queue
            queue_enqueue(queue, page_number);

            // Print eviction execution transcript
            printf("evicted-page=%d,freed-frame=%d\n", evicted_page, pte>>1);
        }
    }
    
    // 4. Calculate frame number and physical address
    const uint32_t frame_num = pte >> 1;
    const uint32_t physical_addr = frame_num << OFFSET_BITS | offset;
    
    // 5. Print execution transcript
    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
           page_number, page_fault, frame_num, physical_addr);

}


/*
* Converts the logical address to a physical address. Allocates frames as required.
*
* Execution transcript:
* evicted-page=<epage>,freed-frame=<fframe>
* page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
*/
void translate_address3(LogicalAddr logical_addr, MMU *mmu) {
    PTE *page_table = mmu->page_table;
    bool *physical_mem = mmu->physical_mem;
    Queue *queue = mmu->page_queue;

    TLB *tlb = mmu->tlb;
    TLBEntry *tlb_entries = tlb->entries;
    TLBCounter *tlb_last_access = tlb->last_access;
    TLBCounter *tlb_counter = &(tlb->counter);
    uint32_t page_number;
    uint32_t offset;
    bool page_fault = false;


    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // Update TLB counter prior to TLB operations
    *tlb_counter = *tlb_counter + 1;

    // 2. Look for TLB entry
    int tlb_size = 0;
    for (int i = 0; i < TLB_SIZE; i++) {
        uint32_t tlb_entry = tlb_entries[i];

        // Check if TLB entry is set
        if ((tlb_entry & 1) == 0) {
            continue;
        }

        // Optional: Mask unused bits (if dirty bits possible)
        const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
        tlb_entry = tlb_entry & ((1 << masked_bits) - 1);

        const uint32_t tlb_page_num = tlb_entry >> (FRAME_NUM_BITS + 1);

        // TLB hit
        if (tlb_page_num == page_number) {
            const uint32_t frame_number = (tlb_entry >> 1) & ((1 << FRAME_NUM_BITS) - 1);

            // Update TLB
            tlb_last_access[i] = *tlb_counter;

            // Print execution transcript and return
            const uint32_t physical_address = frame_number << OFFSET_BITS | offset;
            printf("tlb-hit=%d,page-number=%d,frame=%d,physical-address=%d\n",
                   1,page_number,frame_number,physical_address);
            return;
        }

        // For determining size of TLB later on
        ++tlb_size;
    }

    // 3. If TLB miss, identify the relevant page table entry
    // Print the execution transcript
    printf("tlb-hit=%d,page-number=%d,frame=none,physical-address=none\n",0,page_number);

    uint32_t pte = page_table[page_number];
    
    // 4. Check for page fault
    page_fault = ((pte & 1) == 0);
    bool free_frame = false;
    uint32_t evicted_page;

    if (page_fault) {

        // a) Try to allocate page in increasing frame number
        for (int i = 0; i < N_FRAMES; i++) {
            if (!physical_mem[i]) {
                // Allocate the page into physical memory
                physical_mem[i] = true;

                // Update the page table and PTE
                pte = (i << 1) | 1;
                page_table[page_number] = pte;

                // Add page number to FIFO queue
                queue_enqueue(queue, page_number);

                free_frame = true;
                DEBUG("Frame %d allocated.\n", i);
                break;
            }
        }

        // b) Free a frame according to FIFO algorithm
        if (!free_frame) {
            // Evict oldest page
            queue_dequeue(queue, &evicted_page);

            // Update the pte to point to new frame (can reuse old PTE)
            pte = page_table[evicted_page];

            // Update the page table
            page_table[evicted_page] = pte & 0;
            page_table[page_number] = pte;

            // Add page number to FIFO queue
            queue_enqueue(queue, page_number);

            // Print execution transcript
            printf("evicted-page=%d,freed-frame=%d\n", evicted_page, pte>>1);
        }
    }

    // 5. Calculate frame number and physical address
    const uint32_t frame_number = pte >> 1;
    const uint32_t physical_addr = frame_number << OFFSET_BITS | offset;

    // Update the TLB after TLB miss
    // Case 1: Page fault and frame was freed
    if (page_fault && !free_frame) {
        // Flush TLB entry corresponding to evicted page
        for (int i = 0; i < TLB_SIZE; i++) {
            uint32_t tlb_entry = tlb_entries[i];

            // Check if TLB entry is set
            if ((tlb_entry & 1) == 0) {
                continue;
            } 

            // Optional: Mask unused bits (if dirty bits possible)
            const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
            tlb_entry = tlb_entry & ((1 << masked_bits) - 1);

            uint32_t tlb_page_num = tlb_entry >> (FRAME_NUM_BITS + 1);

            // If evicted page in TLB, flush it
            if (tlb_page_num == evicted_page) {
                tlb_entries[i] = 0;
                --tlb_size;

                // Print execution transcript
                printf("tlb-flush=%d,tlb-size=%d\n", evicted_page, tlb_size);
                printf("tlb-remove=none,tlb-add=%d\n", page_number);

                break;
            }
        }
    // Case 2: Page was accessed or allocated in free frame after page fault
    } else {
        bool tlb_is_full = true;
        int free_tlb_index = 0;

        // Try to find a free spot in the TLB
        for (int i = 0; i < TLB_SIZE; ++i) {
            if ((tlb_entries[i] & 1) == 0) {
                free_tlb_index = i;
                tlb_is_full = false;
            }
        }

        // If no spots, evict an entry according to LRU policy
        if (tlb_is_full) {
            // Note: Ensure free_tlb_index was initialized to 0
            unsigned long oldest_accessed = tlb_last_access[0];

            for (int i = 0; i < TLB_SIZE; i++) {
                if (tlb_last_access[i] < oldest_accessed) {
                    oldest_accessed = tlb_last_access[i];
                    free_tlb_index = i;
                }
            }

            // Get page number of evicted entry (for execution transcript)
            uint32_t evicted_entry = tlb_entries[free_tlb_index];

            // Optional: Mask unused bits (if dirty bits possible)
            const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
            evicted_entry = evicted_entry & ((1 << masked_bits) - 1);

            uint32_t tlb_evicted_page = evicted_entry >> (FRAME_NUM_BITS + 1);

            printf("tlb-remove=%d,tlb-add=%d\n", tlb_evicted_page, page_number);
        } else {
            printf("tlb-remove=none,tlb-add=%d\n", page_number);
        }

        // Create TLB entry
        uint32_t tlb_entry = (page_number << (FRAME_NUM_BITS + 1)) | (frame_number << 1) | 1;

        tlb_entries[free_tlb_index] = tlb_entry;
        tlb_last_access[free_tlb_index] = *tlb_counter;
    }

    // 6. Print execution transcript
    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
        page_number, page_fault, frame_number, physical_addr);
}


