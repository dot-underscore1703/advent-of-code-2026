#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
	if(argc != 3) {
		printf(
			"Usage:\n"
			"%s <INPUT FILE> <1/2>	Use the file contents at the path provided as the AoC data. Specify 1 or 2 afterwards for which part of the puzzle you wish to solve.\n",
			argv[0]
		);
		return 1;
	}
	const char* input_file = argv[1];
	const bool part_one = (strcmp(argv[2], "1") == 0 ? true : false);

	FILE *fptr = NULL;
	fptr = fopen(input_file, "r");

	if(!fptr) {
		perror("error opening file");
		return 1;
	}

	int ch;

	int number_table[10000];

	memset(&number_table, 0, 10000 * sizeof(int));

	char tmp_str[4] = "000";
	int written;

	while((ch = fgetc(fptr)) != EOF) {
		switch(ch) {
			case 10: {
				number_table[atoi(tmp_str)]++;
				written = 0;
				break;
			}
			default: {
				tmp_str[written++] = ch;
				break;
			}
		}
	}
	if(written > 0) {
		number_table[atoi(tmp_str)]++;
		written = 0;
	}

	fclose(fptr);

	int one = -1, two = -1, three = -1;

	for (int i = 0; i < 10000; ++i) {
	    if (number_table[i] == 0) continue;

	    if (part_one) {
	        if (one == -1 || number_table[i] > number_table[one]) {
	            three = two;
	            two = one;
	            one = i;
	        } else if (two == -1 || number_table[i] > number_table[two]) {
	            three = two;
	            two = i;
	        } else if (three == -1 || number_table[i] > number_table[three]) {
	            three = i;
	        }
	    } else {
	        if (one == -1 || number_table[i] < number_table[one]) {
	            three = two;
	            two = one;
	            one = i;
	        } else if (two == -1 || number_table[i] < number_table[two]) {
	            three = two;
	            two = i;
	        } else if (three == -1 || number_table[i] < number_table[three]) {
	            three = i;
	        }
	    }
	}

	char *top_or_bottom = part_one == true ? "Top" : "Bottom";

	printf("%s 3:\n\t1: %d\n\t2: %d\n\t3: %d\nSolution: %d\n", top_or_bottom, one, two, three, one * two * three);

	return 0;
}
