#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	char name[32];
	int x;
	int y;
	bool initialized;
} Point;

Point points[65536];
char *queue[4096];
int queue_len = 0;

uint32_t get_fnv1a_idx(const char *str) {
	uint32_t hash = 2166136261u;
	const char *p = str;
	while (*p) {
		hash ^= (uint8_t)(*p++);
		hash *= 16777619u;
	}
	uint32_t idx = hash % 65536;
	while (points[idx].name[0] != '\0' && strcmp(points[idx].name, str) != 0) {
		idx = (idx + 1) % 65536;
	}
	if (points[idx].name[0] == '\0') {
		strcpy(points[idx].name, str);
	}
	return idx;
}

int parse_line(char *line) {
	const char *delims = " \r\n";

	char *variable = strtok(line, delims);
	if (!variable)
		return 1;

	strtok(NULL, delims);
	char *word = strtok(NULL, delims);
	if (!word)
		return 1;

	if (strcmp(word, "at") == 0) {
		char *coords = strtok(NULL, delims);
		int x, y;
		sscanf(coords, "%d,%d", &x, &y);

		uint32_t idx = get_fnv1a_idx(variable);
		points[idx].x = x;
		points[idx].y = y;
		points[idx].initialized = true;
		return 1;
	}

	if (strcmp(word, "between") == 0) {
		char *p1 = strtok(NULL, delims);
		strtok(NULL, delims);
		char *p2 = strtok(NULL, delims);

		uint32_t idx1 = get_fnv1a_idx(p1);
		uint32_t idx2 = get_fnv1a_idx(p2);

		if (!points[idx1].initialized || !points[idx2].initialized) {
			return 0;
		}

		int new_x = (points[idx1].x + points[idx2].x) / 2;
		int new_y = (points[idx1].y + points[idx2].y) / 2;

		uint32_t idx = get_fnv1a_idx(variable);
		points[idx].x = new_x;
		points[idx].y = new_y;
		points[idx].initialized = true;
		return 1;
	}

	int x, y;
	sscanf(word, "%d,%d", &x, &y);

	strtok(NULL, delims);
	char *comparison = strtok(NULL, delims);

	uint32_t comp_idx = get_fnv1a_idx(comparison);
	if (!points[comp_idx].initialized) {
		return 0;
	}

	int nx = points[comp_idx].x + x;
	int ny = points[comp_idx].y + y;

	uint32_t idx = get_fnv1a_idx(variable);
	points[idx].x = nx;
	points[idx].y = ny;
	points[idx].initialized = true;
	return 1;
}

void recursive_parse_queue() {
	if (queue_len == 0) {
		return;
	}

	int next_queue_len = 0;

	for (int i = 0; i < queue_len; i++) {
		char *line = queue[i];
		char line_copy[256];
		strcpy(line_copy, line);

		if (parse_line(line)) {
			free(line);
		} else {
			strcpy(line, line_copy);
			queue[next_queue_len++] = line;
		}
	}

	if (next_queue_len == queue_len) {
		for (int i = 0; i < next_queue_len; i++) {
			free(queue[i]);
		}
		queue_len = 0;
		return;
	}

	queue_len = next_queue_len;
	recursive_parse_queue();
}

int slot_to_col[65536];
int col_to_slot[2048];
int ncols = 0;
double M[2048][2050];

int get_col(const char *s) {
	uint32_t slot = get_fnv1a_idx(s);
	if (slot_to_col[slot] == -1) {
		slot_to_col[slot] = ncols;
		col_to_slot[ncols++] = slot;
	}
	return slot_to_col[slot];
}

double dabs(double v) { return v < 0 ? -v : v; }
int dround(double v) { return (int)(v + (v >= 0 ? 0.5 : -0.5)); }

int main(int argc, char **argv) {
	if (argc != 3) {
		return 1;
	}

	FILE *fptr = fopen(argv[1], "r");
	if (!fptr) {
		return 1;
	}

	int part = atoi(argv[2]);

	if (part == 1) {
		char line[256];
		while (fgets(line, 256, fptr) != NULL) {
			char line_copy[256];
			strcpy(line_copy, line);

			if (!parse_line(line)) {
				if (queue_len >= 4096) {
					fclose(fptr);
					return 1;
				}
				queue[queue_len++] = strdup(line_copy);
			}
		}
		fclose(fptr);

		recursive_parse_queue();

		uint32_t s = get_fnv1a_idx("SHOVEL");
		printf("%d,%d\n", points[s].x, points[s].y);
		return 0;
	}

	memset(slot_to_col, -1, sizeof(slot_to_col));
	int nrows = 0;
	char line[256];
	const char *delims = " \r\n";

	while (fgets(line, 256, fptr) != NULL) {
		char *v = strtok(line, delims);
		if (!v)
			continue;
		strtok(NULL, delims);
		char *w = strtok(NULL, delims);
		if (!w)
			continue;

		int cv = get_col(v);
		if (strcmp(w, "at") == 0) {
			int x, y;
			sscanf(strtok(NULL, delims), "%d,%d", &x, &y);
			M[nrows][cv] = 1.0;
			M[nrows][2048] = x;
			M[nrows][2049] = y;
			nrows++;
		} else if (strcmp(w, "between") == 0) {
			char *p1 = strtok(NULL, delims);
			strtok(NULL, delims);
			char *p2 = strtok(NULL, delims);
			M[nrows][cv] = 2.0;
			M[nrows][get_col(p1)] = -1.0;
			M[nrows][get_col(p2)] = -1.0;
			nrows++;
		} else {
			int dx, dy;
			sscanf(w, "%d,%d", &dx, &dy);
			strtok(NULL, delims);
			char *c = strtok(NULL, delims);
			M[nrows][cv] = 1.0;
			M[nrows][get_col(c)] = -1.0;
			M[nrows][2048] = dx;
			M[nrows][2049] = dy;
			nrows++;
		}
	}
	fclose(fptr);

	int xcol = get_col("X");
	for (int i = 0; i < nrows; i++) {
		double t = M[i][xcol];
		M[i][xcol] = M[i][ncols - 1];
		M[i][ncols - 1] = t;
	}
	int tmp_slot = col_to_slot[xcol];
	col_to_slot[xcol] = col_to_slot[ncols - 1];
	col_to_slot[ncols - 1] = tmp_slot;
	slot_to_col[col_to_slot[xcol]] = xcol;
	slot_to_col[col_to_slot[ncols - 1]] = ncols - 1;

	int pr = 0;
	int pcol[2048];
	memset(pcol, -1, sizeof(pcol));

	for (int col = 0; col < ncols && pr < nrows; col++) {
		int sel = pr;
		for (int i = pr; i < nrows; i++)
			if (dabs(M[i][col]) > dabs(M[sel][col]))
				sel = i;
		if (dabs(M[sel][col]) < 1e-9)
			continue;
		for (int j = col; j <= 2049; j++) {
			double t = M[pr][j];
			M[pr][j] = M[sel][j];
			M[sel][j] = t;
		}
		double d = M[pr][col];
		for (int j = col; j <= 2049; j++)
			M[pr][j] /= d;
		for (int i = 0; i < nrows; i++) {
			if (i != pr && dabs(M[i][col]) > 1e-9) {
				double f = M[i][col];
				for (int j = col; j <= 2049; j++)
					M[i][j] -= f * M[pr][j];
			}
		}
		pcol[pr] = col;
		pr++;
	}

	for (int r = 0; r < pr; r++) {
		int col = pcol[r];
		bool unique = true;
		for (int c = col + 1; c < ncols; c++) {
			if (dabs(M[r][c]) > 1e-7) {
				unique = false;
				break;
			}
		}
		if (unique) {
			uint32_t slot = col_to_slot[col];
			points[slot].x = dround(M[r][2048]);
			points[slot].y = dround(M[r][2049]);
			points[slot].initialized = true;
		}
	}

	uint32_t s = get_fnv1a_idx("X");
	if (points[s].initialized) {
		printf("%d,%d\n", points[s].x, points[s].y);
	}
	return 0;
}
