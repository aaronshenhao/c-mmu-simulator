#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mem_defs.h"
#include "mem_types.h"
#include "mmu.h"

void do_task_1(MMU *mmu, LogicalAddr logical_addr);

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
    unsigned int line_num = 0;
    char buffer[MAX_LINE_LENGTH];
    char *end_ptr; // Used by strtol

    // Initialize MMU
    MMU *mmu = NULL;

    void (*task_func)(MMU *mmu, LogicalAddr logical_addr) = translate_address;

    if (strcmp(task, "task1") == 0) {
        task_func = do_task_1;
    } else if (strcmp(task, "task2") == 0) {
        mmu = mmu_init(false, false);
    } else if (strcmp(task, "task3") == 0) {
        mmu = mmu_init(true, false);
    } else if (strcmp(task, "task4") == 0) {
        mmu = mmu_init(true, true);
    } else {
        fprintf(stderr, "Task %s is not recognized.\n", task);
        return 1;
    }

    // Read the file line by line
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        line_num++;

        // Convert line to long number
        const LogicalAddr logical_addr = strtoull(buffer, &end_ptr, 10);

        // Check if conversion was successful
        if (errno == ERANGE) {
            fprintf(stderr, "Address %s on line %u is out of range.\n", buffer,
                    line_num);
            return 1;
        }

        task_func(mmu, logical_addr);
    }

    // Cleanup
    fclose(fp);
    mmu_destroy(mmu);

    return 0;
}


void do_task_1(MMU *mmu, LogicalAddr logical_addr) {
    PageNumber page_number;
    Offset offset;
    parse_address(logical_addr, &page_number, &offset);
}

