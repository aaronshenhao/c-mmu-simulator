#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>

int main(int argc, char* argv[]) {

    // Parse arguments
    // -f: filename
    // -t: taks number {task1, task2, ..., task4}
    int opt;
    bool f_present = false;
    bool t_present = false;

    while ((opt = getopt(argc, argv, ":f:t:")) != -1) {
        switch (opt) {
            case 'f':
                f_present = true;
                printf("Filename provided: %s\n", optarg);
                break;
            case 't':
                t_present = true;
                printf("Selected task: %s\n", optarg);
                break;
            // Exit program with error (-1 return value)
            case ':':
                printf("Required option -%c was not provided.\n", optopt);
                return 1;
            case '?':
                printf("Unknown option: -%c\n", opt);
                return 1;
        }
    }

    // Check for required arguments:
    if (!f_present) {
        printf("Error: Option -f (filename) required but not provided.\n");
        return 1;
    }

    if (!t_present) {
        printf("Error: Option -t (task name) required but not provided.\n");
        return 1;
    }
    
    return 0;
}
