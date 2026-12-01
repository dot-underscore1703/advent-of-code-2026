#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
	if(argc != 2) {
		printf(
			"Usage:\n"
			"%s <INPUT FILE>	Use the file contents at the path provided as the AoC data.\n",
			argv[0]
		);
		return 1;
	}
	const char* input_file = argv[1];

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

	int one = 0, two = 0, three = 0;

	for (int i = 0; i < 10000; ++i) {
	    if (number_table[i] > number_table[one]) {
	        three = two;
	        two = one;
	        one = i;
	    } else if (number_table[i] > number_table[two]) {
	        three = two;
	        two = i;
	    } else if (number_table[i] > number_table[three]) {
	        three = i;
	    }
	}

	printf("Top 3:\n\t1: %d\n\t2: %d\n\t3: %d\nSolution: %d\n", one, two, three, one * two * three);

	return 0;
}
