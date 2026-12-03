#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
	if(argc != 3) {
		printf(
			"Usage:\n\t"
			"%s <INPUT FILE> <1/2>\tCalculate the solution of the provided part based on the input based in the provided file.",
			argv[0]
		);
		return 1;
	}

	FILE *fptr = fopen(argv[1], "r");
	if(!fptr){
		perror("Error opening file");
		return 1;
	}

	int ch = 0;

	char rows[1000][1000];
	size_t row_written = 0;
	size_t num_rows = 0;
	
	while((ch = fgetc(fptr)) != EOF) {
		switch(ch){
			case '\n':{
				rows[num_rows++][row_written] = '\0';
				row_written = 0;
				break;
			}
			default: {
				rows[num_rows][row_written++] = ch;
				break;
			}
		} 
	}

	fclose(fptr);

	size_t num_squares = 0;
	size_t row_len = strlen(rows[0]);

	if (strcmp(argv[2], "1") == 0){
		for (size_t row = 0; row < num_rows; ++row) {
			for (size_t scol = 0; scol < row_len; ++scol) {
				if (rows[row][scol] == '#') {
					// point 1 confirmed
					for (size_t col = scol + 1; col < row_len; ++col) {
						if (rows[row][col] == '#') {
							// point 2 confirmed
							size_t length = col - scol;
							if (row + length < num_rows &&
							    rows[row + length][scol] == '#' &&
							    rows[row + length][col] == '#') {
							    // square confirmed
								++num_squares;
							}
						}
					}
				}
			}
		}
	}else if(strcmp(argv[2], "2") == 0) {
		for(size_t srow = 0; srow < num_rows; ++srow) {
			for(size_t scol = 0; scol < row_len; ++scol) {
				if(rows[srow][scol] == '#') {
					// point 1 confirmed
					for(size_t row = srow; row < num_rows; ++row) {
						for(size_t col = scol + 1; col < row_len; ++col) {
							if(rows[row][col] == '#'){
								// point 2 confirmed

								// im actually so proud of myself for figuring this out
								// basically the algorithm to find point 3 is:
								// P3X = P2X - (P2Y - P1Y)
								// P3Y = P2Y + (P2X - P1X)

								int p3col = col - (row - srow);
								int p3row = row + (col - scol);

								if (p3row >= 0 && p3row < (int)num_rows &&
								    p3col >= 0 && p3col < (int)row_len &&
								    rows[p3row][p3col] == '#') {
								    // point 3 confirmed

								    int p4col = p3col - (p3row - row);
								    int p4row = p3row + (p3col - col);

								    if (p4row >= 0 && p4row < (int)num_rows &&
								        p4col >= 0 && p4col < (int)row_len &&
								        rows[p4row][p4col] == '#') {
								        // point 4 confirmed
								        ++num_squares;
								    }
								} 
							}
						}
					}
				}
			}
		}
	}

	printf("%zu\n", num_squares);
	
}
