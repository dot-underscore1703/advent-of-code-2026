#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
	FILE *fptr = fopen(argv[1], "r");

	char seed[256];
	size_t pwd_start, pwd_len;
	fscanf(fptr, " Seed: %255s Password start: %zu Password length: %zu", seed,
		   &pwd_start, &pwd_len);

	size_t written = strlen(seed);
	char *buffer = malloc(written + 50005001);
	memcpy(buffer, seed, written + 1);

	for (size_t n = 1; written < pwd_start + pwd_len; ++n) {
		char *start = buffer + n - 1;
		char another_temp_buffer[10001];
		memcpy(another_temp_buffer, start, n);

		size_t left = 0;
		size_t right = n - 1;

		while (left < right) {
			char temp = another_temp_buffer[left];
			another_temp_buffer[left] = another_temp_buffer[right];
			another_temp_buffer[right] = temp;

			left++;
			right--;
		}

		memcpy(buffer + written, another_temp_buffer, n);
		written += n;
	}

	if (strcmp(argv[2], "2") == 0) {
		size_t slen = strlen(seed);
		for (size_t k = 0; k < pwd_len; ++k) {
			uint64_t idx = pwd_start + 100000000000000ULL + k;
			while (idx > slen) {
				uint64_t d = idx - slen;
				uint64_t n = (uint64_t)((sqrt(8.0 * d + 1.0) - 1.0) / 2.0);
				while (n * (n + 1) / 2 < d)
					n++;
				while ((n - 1) * n / 2 >= d)
					n--;
				uint64_t off = d - (n - 1) * n / 2 - 1;
				idx = 2 * n - 1 - off;
			}
			putchar(seed[idx - 1]);
		}
		putchar('\n');
	}

	buffer[written] = '\0';
	printf("%.*s\n", (int)pwd_len, buffer + pwd_start - 1);
}
