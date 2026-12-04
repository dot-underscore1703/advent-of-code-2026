#include <stdio.h>
#include <stdbool.h>
#include <string.h>

int main(int argc, char **argv) {
	if(argc != 3) {
		printf(
			"Usage:\n\t"
			"%s <INPUT FILE> <1/2>\tGet the solution for the provided part, gathering input from the provided input file."
			, argv[0]	
		);
		return 1;
	}

	FILE *fptr = fopen(argv[1], "r");

	if(!fptr) {
		perror("Fuck you");
		return 1;
	}

	size_t total_cost = 0;
	int ch;

	static char data_buf[100000]; 
	size_t written = 0;

	while((ch = fgetc(fptr)) != EOF) {
		data_buf[written++] = ch;
	}
	data_buf[written] = '\0';
	fclose(fptr);

	static char rows[6000][64];
	size_t col = 0;
	size_t row = 0;

	for(size_t i = 0; i < written; ++i) { 
		if(data_buf[i] == '\n') {
			if(strcmp("1",argv[2]) == 0){
				rows[row][col] = '\0';
				++row;
				col = 0;
			}else if(strcmp("2",argv[2]) == 0) {
			}
			continue;
		}
		rows[row][col++] = data_buf[i];	
	}
	if(col > 0) {
	    rows[row][col] = '\0';
	    ++row;
	}

	for(size_t i = 0; i < row; ++i) { 
		char *string = rows[i];
		size_t n = strlen(string);

		for(size_t maxlen = 1; maxlen <= n; ++maxlen){
		    char known[100000];
		    memset(known, '?', maxlen);

		    bool valid = true;

		    for(size_t y = 0; y < n; ++y){
		        char c = string[y];
		        if(c == '?') continue;

		        size_t pos = y % maxlen;

		        if(known[pos] == '?'){
		            known[pos] = c;
		        } else if(known[pos] != c){
		            valid = false;
		            break;
		        }
		    }

		    if(valid){
		        total_cost += maxlen;
		        break;
		    }
		}

	}
	
	printf("Total cost: %zu\n",total_cost);
}
