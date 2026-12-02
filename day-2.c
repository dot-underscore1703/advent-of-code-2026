#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int rank[256];

void init_rank(const char *order) {
	for (int i = 0; i < 256; ++i) {
		rank[i] = 256; 
	}

	int len = strlen(order);
	for (int i = 0; i < len; ++i) {
		rank[(unsigned char)order[i]] = i; 
	}
}

int compare(const void *a, const void *b) {
	return rank[*(const unsigned char *)a] - rank[*(const unsigned char *)b];
}

void sort_input(char *input) {
	qsort(input, strlen(input), sizeof(char), compare);
}

int main(int argc, char **argv) {
	if (argc < 3) {
		printf(
			"Usage:\n"
			"\t%s <INPUT FILE> <1/2>    Specify the file to read the input from and the part of the puzzle to solve.\n",
			argv[0]
		);
		return 1;
	}

	const char *input_path = argv[1];
	FILE *fptr = fopen(input_path, "r");
	if (!fptr) {
		perror("Error opening file");
		return 1;
	}

	bool is_first = strcmp(argv[2], "1") == 0;
	int offset = 0;
	size_t distance_travelled = 0;

	char input[2000];
	size_t written = 0;
	int ch;

	while ((ch = fgetc(fptr)) != EOF && written < sizeof(input) - 1) {
		input[written++] = (char)ch;
	}
	input[written] = '\0';
	fclose(fptr);

	if (!is_first) {
		init_rank("rvbgyo"); 
		sort_input(input);
	}

	for (size_t i = 0; input[i] != '\0'; i++) {
		int target;

		switch (input[i]) {
			case 'r': target = 0; break;
			case 'o': target = 1; break;
			case 'y': target = 2; break;
			case 'g': target = 3; break;
			case 'b': target = 4; break;
			case 'v': target = 5; break;
			default: continue;
		}

		int distance = (target - offset + 6) % 6;
		if (distance == 0) {
			distance = 6;
		}

		distance_travelled += distance;
		offset = target;
	}

	printf("\nTotal distance: %zu\n", distance_travelled);
	return 0;
}
