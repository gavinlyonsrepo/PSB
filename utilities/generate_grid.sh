#!/bin/bash

# Output file
output_file="level2.txt"

# Grid dimensions
cols=124
rows=68

# background tile
bgtile=208
# Create the grid
> "$output_file"  # Clear the file if it exists
for ((i = 0; i < rows; i++)); do
	line=""
	for ((j = 0; j < cols; j++)); do
		line+=$bgtile
		if (( j < cols - 1 )); then
			line+=" "
		fi
	done
	echo "$line" >> "$output_file"
done

echo "Grid saved to $output_file"
