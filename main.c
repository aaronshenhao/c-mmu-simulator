#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>

#ifndef NDEBUG
#   define DEBUG(format, ...) fprintf(stderr, format, ## __VA_ARGS__)
#else
#   define DEBUG(format, ...)
#endif

#define OFFSET_BITS 12
#define PAGE_NUM_BITS 10
#define MAX_LINE_LENGTH 32 // Assuming largest possible address is ULLONG_MAX (8 bytes)

#define BITS_PER_BYTE 8

// TODO: Debug statements + stderr
// TODO: % in filename edge case , file/fgets error handling

void parse_address(uint32_t logical_addr);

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
        parse_address(logical_addr);
    }

    fclose(fp);
    
    return 0;
}

/*
* Extracts the page number and offset, and prints an execution transcript in the form:
* logical-address=<laddress>,page-number=<pnumber>,offset=<poffset>
*/
void parse_address(uint32_t logical_addr) {
    const int masked_bits = OFFSET_BITS + PAGE_NUM_BITS;
    const int masked_addr = logical_addr & ((1 << masked_bits) - 1);
    const int page_num = masked_addr >> OFFSET_BITS;
    const int offset = masked_addr & ((1 << OFFSET_BITS) - 1);

    printf("logical-address=%d,page-number=%d,offset=%d\n", logical_addr, page_num, offset);
}

/*
* Converts the logical address to a physical address. Allocates frames as required.
*/
void translate_address(uint32_t logical_addr) {
        
}
