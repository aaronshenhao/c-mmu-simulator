#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>

#define MAX_LINE_LENGTH 32 // Assuming largest possible address is ULONG_MAX

// TODO: Debug statements + stderr
// TODO: (maybe) errono, % in filename edge case , file/fgets error handling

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
                printf("Filename provided: %s\n", optarg);
                break;
            case 't':
                task = optarg;
                printf("Selected task: %s\n", optarg);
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
        // 3 cases: negative inputs, non-digits, blank input

        // Convert line to long number
        long long address = strtoull(buffer, &end_ptr, 10);

        // Check if conversion was successful
        if (errno == ERANGE) {
            fprintf(stderr, "Address %s on line %d is out of range.\n", buffer, line_num);
            return 1;
        }

        printf("%d: %llu\n", line_num, address);
    }

    fclose(fp);
    
    return 0;
}
