#!/bin/bash

OUTPUT_FILE="combined_project.txt"
> "$OUTPUT_FILE"

shopt -s nullglob

count=0
# Loop through Makefile/makefile first, followed by all .c files
for file in ./Makefile ./*.c; do
    [ -f "$file" ] || continue
    filename=$(basename "$file")

    echo "Merging: $filename"

    {
        echo "=========================================="
        echo "FILE: $filename"
        echo "=========================================="
        echo ""
        cat "$file"
        echo -e "\n\n"
    } >> "$OUTPUT_FILE"

    ((count++))
done

echo "Done! Merged $count file(s) into $OUTPUT_FILE."
