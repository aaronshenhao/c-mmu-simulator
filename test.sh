#!/bin/bash

# Default to "cases" directory if no argument provided
TEST_DIR=${1:-"cases"}

passed=0
failed=0

echo "Running tests from directory: $TEST_DIR"

# Find all .txt files and check for matching .out files
find "$TEST_DIR" -name "*.txt" | while read -r txt_file; do
    out_file="${txt_file%.txt}.out"
    
    # If matching .out file exists, run the test
    if [ -f "$out_file" ]; then
        echo -n "Testing ${txt_file}: "
        
        # Extract task name correctly - assuming directories like cases.hidden/task1/file.txt
        # This gets the parent directory name that starts with "task"
        task=$(echo "$txt_file" | grep -o 'task[0-9][^/]*')
        
        if [ -z "$task" ]; then
            echo "SKIP (couldn't determine task name)"
            continue
        fi
        
        # Run translate and pipe to diff, capturing exit codes
        ./translate -f "$txt_file" -t "$task" | diff - "$out_file" >/dev/null
        status=(${PIPESTATUS[*]})
        
        if [ ${status[0]} -eq 0 ] && [ ${status[1]} -eq 0 ]; then
            echo "PASS"
            ((passed++))
        else
            echo "FAIL (translate_code: ${status[0]}, diff_code: ${status[1]})"
            ((failed++))
        fi
    fi
done

echo "Summary: $passed passed, $failed failed"
