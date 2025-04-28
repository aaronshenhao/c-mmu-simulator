#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mem_defs.h"
#include "mem_types.h"
#include "mmu.h"
#include "page_table.h"
#include "queue.h"

inline PhysicalAddr calculate_physical_address(FrameNumber frame_number,
                                               Offset offset);

void parse_address(uint32_t logical_addr, uint32_t *page_number,
                   uint32_t *offset);
void do_task_1(LogicalAddr logical_addr, MMU *mmu);
void translate_address2(LogicalAddr logical_addr, MMU *mmu);
void translate_address3(LogicalAddr logical_addr, MMU *mmu);

int main(int argc, char *argv[]) {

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
            break;
        case 't':
            task = optarg;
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
        fprintf(stderr,
                "Error: Option -f (filename) required but not provided.\n");
        return 1;
    }

    if (task == NULL) {
        fprintf(stderr,
                "Error: Option -t (task name) required but not provided.\n");
        return 1;
    }

    // Read the file=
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
    PageNumber queue_buffer[N_FRAMES];
    queue_init(mmu.page_queue, queue_buffer, N_FRAMES);

    // Initialize TLB (assumes MMU struct already zeroed)
    for (int i = 0; i < TLB_CAPACITY; i++) {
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
        // Edge cases: negative inputs, non-digits, blank input, line longer
        // than MAX_LINE_LENGTH stroul size

        // Convert line to long number
        const uint32_t logical_addr = strtoul(buffer, &end_ptr, 10);

        // Check if conversion was successful
        if (errno == ERANGE) {
            fprintf(stderr, "Address %s on line %d is out of range.\n", buffer,
                    line_num);
            return 1;
        }

        task_func(logical_addr, &mmu);
    }

    fclose(fp);

    return 0;
}

/*
 * Extracts the page number and offset.=
 *
 *
 * Execution transcript:
 * logical-address=<laddress>,page-number=<pnumber>,offset=<poffset>
 */
void parse_address(LogicalAddr logical_addr, PageNumber *page_number,
                   Offset *offset) {
    // Mask the unused bits
    const LogicalAddr masked_bits = OFFSET_BITS + PAGE_NUM_BITS;
    const LogicalAddr masked_addr = logical_addr & ((1 << masked_bits) - 1);

    // Get the page number and offset
    *page_number = masked_addr >> OFFSET_BITS;
    *offset = masked_addr & ((1 << OFFSET_BITS) - 1);

    // Print execution transcript
    printf("logical-address=%d,page-number=%d,offset=%d\n", logical_addr,
           *page_number, *offset);
}

void do_task_1(LogicalAddr logical_addr, MMU *mmu) {
    PageNumber page_number;
    Offset offset;
    parse_address(logical_addr, &page_number, &offset);
}

/*
 * Converts the logical address to a physical address. Allocates frames as
 * required.
 *
 * Execution transcript:
 * evicted-page=<epage>,freed-frame=<fframe>
 * page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
 */
void translate_address2(LogicalAddr logical_addr, MMU *mmu) {
    PTE *page_table = mmu->page_table;
    uint32_t page_number;
    uint32_t offset;
    FrameNumber frame_number = -1;

    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // 2. Look up page entry
    const bool page_fault =
        !page_lookup(page_table, page_number, &frame_number);

    // a) If page fault, allocate page to free frame and update page table entry
    if (page_fault) {
        handle_page_fault(mmu, page_number, &frame_number);
    }

    // 4. Calculate frame number and physical address
    const uint32_t physical_addr = calculate_physical_address(frame_number, offset);

    // 5. Print execution transcript
    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
           page_number, page_fault, frame_number, physical_addr);
}

/*
 * Converts the logical address to a physical address. Allocates frames as
 * required.
 *
 * Execution transcript:
 * evicted-page=<epage>,freed-frame=<fframe>
 * page-number=<pnumber>,page-fault=<pfault>,frame-number=<fnumber>,physical-address=<paddress>
 */
void translate_address3(LogicalAddr logical_addr, MMU *mmu) {
    PTE *page_table = mmu->page_table;

    TLB *tlb = mmu->tlb;
    uint32_t page_number;
    uint32_t offset;
    FrameNumber frame_number = -1;

    // 1. Extract page number and offset
    parse_address(logical_addr, &page_number, &offset);

    // 2. Look for valid entry in TLB
    if (tlb_lookup(tlb, page_number, &frame_number)) {
        const PhysicalAddr physical_addr = calculate_physical_address(frame_number, offset);
        printf("tlb-hit=%d,page-number=%d,frame=%d,physical-address=%d\n",
                1, page_number, frame_number, physical_addr);
        return;
    } else {
        printf("tlb-hit=%d,page-number=%d,frame=none,physical-address=none\n", 0,
            page_number);
    }


    // 3. Look up page entry
    const bool page_fault =
        !page_lookup(page_table, page_number, &frame_number);


    // 4.  Handle page fault
    if (page_fault) {
        handle_page_fault(mmu, page_number, &frame_number);
    }

    // 5. Update TLB according to LRU policy
    tlb_update(tlb, page_number, frame_number);
    // 6. Print execution transcript

    const uint32_t physical_addr =
        calculate_physical_address(frame_number, offset);

    printf("page-number=%d,page-fault=%d,frame-number=%d,physical-address=%d\n",
           page_number, page_fault, frame_number, physical_addr);
}
