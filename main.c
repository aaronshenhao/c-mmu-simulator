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

// For IO (large enough to fit >64 bit address sizes)
#define MAX_LINE_LENGTH 32

#define BITS_PER_BYTE 8

// TODO: Debug statements + stderr
// TODO: % in filename edge case , file/fgets error handling

void parse_address(uint32_t logical_addr, uint32_t* page_number, uint32_t* offset);
void translate_address(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem);
void translate_address2(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem, Queue *queue);
void translate_address3(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem, Queue *queue,
                        uint32_t *tlb, unsigned long *tlb_last_access, unsigned long *tlb_counter);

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

    int line_num = 0;
    char buffer[MAX_LINE_LENGTH];
    char *end_ptr; // Used by strtol

    // Initialize page table and physical memory (set present bit to 0)
    uint32_t page_table[N_PAGES] = {0};
    bool physical_mem[N_FRAMES] = {false};

    // Initialize queue for FIFO
    Queue queue;
    QueueItem queue_buffer[N_FRAMES];
    queue_init(&queue, queue_buffer, N_FRAMES);

    // Initialize TLB
    uint32_t tlb[TLB_SIZE] = {0};
    unsigned long tlb_last_access[TLB_SIZE] = {ULONG_MAX};
    unsigned long tlb_counter = 0;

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

        // Decide what task to do
        if (strcmp(task, "task1") == 0) {
            uint32_t page_number;
            uint32_t offset;
            parse_address(logical_addr, &page_number, &offset);
        } else if (strcmp(task, "task2") == 0) {
            translate_address(logical_addr, page_table, physical_mem);
        } else if (strcmp(task, "task3") == 0) {
            translate_address2(logical_addr, page_table, physical_mem, &queue);
        } else if (strcmp(task, "task4") == 0) {
            translate_address3(logical_addr, page_table, physical_mem, &queue, tlb, tlb_last_access, &tlb_counter);
        }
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
void parse_address(uint32_t logical_addr, uint32_t *page_number, uint32_t *offset) {
    // Mask the unused bits
    const int masked_bits = OFFSET_BITS + PAGE_NUM_BITS;
    const int masked_addr = logical_addr & ((1 << masked_bits) - 1);

    // Get the page number and offset
    *page_number = masked_addr >> OFFSET_BITS;
    *offset = masked_addr & ((1 << OFFSET_BITS) - 1);

    // Print execution transcript
    printf("logical-address=%d,page-number=%d,offset=%d\n", logical_addr, *page_number, *offset);
}

/*
* Converts the logical address to a physical address. Allocates frames as required.
*
* Execution transcript:
* page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
*/
void translate_address(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem) {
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
void translate_address2(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem, Queue *queue) {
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
void translate_address3(uint32_t logical_addr, uint32_t *page_table, bool *physical_mem, Queue *queue,
                        uint32_t *tlb, unsigned long *tlb_last_access, unsigned long *tlb_counter) {
    uint32_t page_number;
    uint32_t offset;
    uint32_t frame_number = -1; // Set to prevent not set errors
    bool page_fault = false;


    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // Update TLB counter
    *tlb_counter = *tlb_counter + 1;

    // 2. Look for TLB entry
    int tlb_size = 0;
    for (int i = 0; i < TLB_SIZE; i++) {
        uint32_t tlb_entry = tlb[i];

        // Check if TLB entry is set
        if ((tlb_entry & 1) == 0) {
            continue;
        }

        // Optional: Mask unused bits (if dirty bits possible)
        const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
        tlb_entry = tlb_entry & ((1 << masked_bits) - 1);

        uint32_t tlb_page_num = tlb_entry >> (FRAME_NUM_BITS + 1);

        // TLB hit
        if (tlb_page_num == page_number) {
            frame_number = (tlb_entry >> 1) & ((1 << FRAME_NUM_BITS) - 1);

            // Update TLB
            tlb_last_access[i] = *tlb_counter;

            // Print execution transcript
            uint32_t physical_address = frame_number << OFFSET_BITS | offset;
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

    if (page_fault) {
        bool free_frame = false;

        // a) Try to allocate page in increasing frame number
        for (int i = 0; i < N_FRAMES; i++) {
            if (!physical_mem[i]) {
                // Allocate the page into physical memory
                physical_mem[i] = true;
                frame_number = i;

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

            // Print execution transcript
            printf("evicted-page=%d,freed-frame=%d\n", evicted_page, pte>>1);

            // Flush TLB entry corresponding to evicted page
            for (int i = 0; i < TLB_SIZE; i++) {
                uint32_t tlb_entry = tlb[i];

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
                    tlb[i] = 0;

                    // Print execution transcript
                    printf("tlb-flush=%d,tlb-size=%d\n", evicted_page, tlb_size);

                    break;
                }
            }

            // Set the frame number to the freed frame
            frame_number = pte >> 1;

            // Print eviction execution transcript
        } else {
            // Add page to TLB
            bool tlb_is_full = true;
            int free_tlb_index = 0;

            // Try to find a free spot in the TLB
            for (int i = 0; i < TLB_SIZE; i++) {
                if ((tlb[i] & 1) == 0) {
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

                // Print the execution transcript

                // Get page number of evicted entry
                uint32_t evicted_entry = tlb[free_tlb_index];

                // Optional: Mask unused bits (if dirty bits possible)
                const int masked_bits = PAGE_NUM_BITS + FRAME_NUM_BITS + 1;
                evicted_entry = evicted_entry & ((1 << masked_bits) - 1);

                uint32_t evicted_page_num = evicted_entry >> (FRAME_NUM_BITS + 1);

                printf("tlb-remove=%d,tlb-add=%d\n", evicted_page_num, page_number);
            } else {
                printf("tlb-remove=none,tlb-add=%d\n", page_number);
            }

            // Create TLB entry
            uint32_t tlb_entry = (page_number << (FRAME_NUM_BITS + 1)) | (frame_number << 1) | 1;

            tlb[free_tlb_index] = tlb_entry;
            tlb_last_access[free_tlb_index] = *tlb_counter;
        }
    }

    // 5. Calculate frame number and physical address
    const uint32_t physical_addr = frame_number << OFFSET_BITS | offset;
    
    // 6. Print execution transcript
    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
        page_number, page_fault, frame_number, physical_addr);
}


