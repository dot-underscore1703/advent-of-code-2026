#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Point {
	int value;
	int neighbour_count;
	struct Point *neighbours[4];
	bool exists;
} Point;

Point points[3000] = {0};
Point *queue[3000] = {0};
int distances[3000][3000] = {0};
bool checked[3000] = {0};

int gx[3000] = {0};
int gy[3000] = {0};
bool placed[3000] = {0};
int grid_occ[6005][6005] = {0};
int dx[4] = {1, 0, -1, 0};
int dy[4] = {0, 1, 0, -1};
int total_nodes = 0;

void add_neighbour(int src, int dst) {
	if (!points[src].exists)
		points[src] = (Point){.value = src, .exists = true};
	if (!points[dst].exists)
		points[dst] = (Point){.value = dst, .exists = true};

	for (int i = 0; i < points[src].neighbour_count; ++i) {
		if (points[src].neighbours[i] == &points[dst])
			return;
	}

	points[src].neighbours[points[src].neighbour_count++] = &points[dst];
	points[dst].neighbours[points[dst].neighbour_count++] = &points[src];
}

int bfs(Point *start) {
	int s = start->value;
	int f = 0;
	int r = 0;
	int max_d = 0;

	memset(checked, 0, sizeof(checked));
	checked[s] = true;
	queue[r++] = start;

	while (f < r) {
		Point *c = queue[f++];
		int d = distances[s][c->value];
		if (d > max_d)
			max_d = d;

		for (int i = 0; i < c->neighbour_count; ++i) {
			Point *n = c->neighbours[i];
			if (!checked[n->value]) {
				checked[n->value] = true;
				distances[s][n->value] = d + 1;
				queue[r++] = n;
			}
		}
	}

	return max_d;
}

bool can_place(int v, int nx, int ny) {
	if (nx < -3000 || nx > 3000 || ny < -3000 || ny > 3000)
		return false;

	if (grid_occ[nx + 3000][ny + 3000])
		return false;

	int adj_placed = 0;
	for (int i = 0; i < points[v].neighbour_count; ++i) {
		int w = points[v].neighbours[i]->value;
		if (placed[w]) {
			if (abs(gx[w] - nx) + abs(gy[w] - ny) != 1)
				return false;
			adj_placed++;
		}
	}

	if (adj_placed == 0)
		return false;

	for (int d = 0; d < 4; ++d) {
		int nb = grid_occ[nx + dx[d] + 3000][ny + dy[d] + 3000];
		if (nb != 0) {
			bool is_neighbor = false;
			for (int i = 0; i < points[v].neighbour_count; ++i) {
				if (points[v].neighbours[i]->value == nb) {
					is_neighbor = true;
					break;
				}
			}
			if (!is_neighbor)
				return false;
		}
	}

	return true;
}

bool solve(int count) {
	if (count == total_nodes) {
		for (int flip = 0; flip < 2; ++flip) {
			for (int rot = 0; rot < 4; ++rot) {
				int tx[4];
				int ty[4];

				for (int id = 1; id <= 3; ++id) {
					int x = flip ? -gx[id] : gx[id];
					int y = gy[id];

					for (int k = 0; k < rot; ++k) {
						int t = x;
						x = -y;
						y = t;
					}

					tx[id] = x;
					ty[id] = y;
				}

				int ox = 47 - tx[1];
				int oy = 30 - ty[1];

				if (tx[2] + ox == 29 && ty[2] + oy == 59 && tx[3] + ox == 56 &&
					ty[3] + oy == 35) {
					int x = flip ? -gx[2026] : gx[2026];
					int y = gy[2026];

					for (int k = 0; k < rot; ++k) {
						int t = x;
						x = -y;
						y = t;
					}

					printf("Answer: %d,%d\n", x + ox, y + oy);
					return true;
				}
			}
		}
		return false;
	}

	int best_v = -1;
	int min_choices = 5;
	int cand_x[4];
	int cand_y[4];

	for (int v = 0; v < 3000; ++v) {
		if (!points[v].exists || placed[v])
			continue;

		bool has_placed_nb = false;
		int anchor = -1;
		for (int i = 0; i < points[v].neighbour_count; ++i) {
			int w = points[v].neighbours[i]->value;
			if (placed[w]) {
				has_placed_nb = true;
				anchor = w;
				break;
			}
		}

		if (!has_placed_nb)
			continue;

		int choices = 0;
		int tx[4];
		int ty[4];

		for (int d = 0; d < 4; ++d) {
			int nx = gx[anchor] + dx[d];
			int ny = gy[anchor] + dy[d];
			if (can_place(v, nx, ny)) {
				tx[choices] = nx;
				ty[choices] = ny;
				choices++;
			}
		}

		if (choices == 0)
			return false;

		if (choices < min_choices) {
			min_choices = choices;
			best_v = v;
			for (int c = 0; c < choices; ++c) {
				cand_x[c] = tx[c];
				cand_y[c] = ty[c];
			}
			if (min_choices == 1)
				break;
		}
	}

	if (best_v == -1)
		return false;

	for (int c = 0; c < min_choices; ++c) {
		int nx = cand_x[c];
		int ny = cand_y[c];

		gx[best_v] = nx;
		gy[best_v] = ny;
		placed[best_v] = true;
		grid_occ[nx + 3000][ny + 3000] = best_v;

		if (solve(count + 1))
			return true;

		placed[best_v] = false;
		grid_occ[nx + 3000][ny + 3000] = 0;
	}

	return false;
}

int main(int argc, char **argv) {
	if (argc != 3) {
		printf("Usage:\n\t"
			   "%s <INPUT FILE> <1/2>\tGet the solution for the provided part, "
			   "gathering input from the provided input file.",
			   argv[0]);
		return 1;
	}

	FILE *fptr = fopen(argv[1], "r");

	if (!fptr) {
		perror("Fuck you");
		return 1;
	}

	char line[256];
	while (fgets(line, sizeof(line), fptr)) {
		char *tok = strtok(line, "-");
		char *rest = strtok(NULL, "-");
		if (!tok || !rest)
			continue;

		int src = atoi(tok);
		for (char *num = strtok(rest, ",\r\n"); num;
			 num = strtok(NULL, ",\r\n"))
			add_neighbour(src, atoi(num));
	}

	fclose(fptr);

	Point *centre = NULL;
	int best = INT_MAX;

	for (int i = 0; i < 3000; ++i) {
		if (!points[i].exists)
			continue;

		total_nodes++;
		int d = bfs(&points[i]);
		if (d < best) {
			best = d;
			centre = &points[i];
		}
	}

	if (strcmp("1", argv[2]) == 0) {
		if (centre)
			printf("Centre: %d\n", centre->value);
		return 0;
	}

	bool found = false;

	for (int a = 0; a < 3000 && !found; ++a) {
		if (!points[a].exists)
			continue;

		for (int i = 0; i < points[a].neighbour_count && !found; ++i) {
			for (int j = i + 1; j < points[a].neighbour_count && !found; ++j) {
				int b = points[a].neighbours[i]->value;
				int d = points[a].neighbours[j]->value;

				for (int k = 0; k < points[b].neighbour_count && !found; ++k) {
					int c = points[b].neighbours[k]->value;

					if (c != a && distances[c][d] == 1) {
						gx[a] = 0;
						gy[a] = 0;
						placed[a] = true;
						grid_occ[3000][3000] = a;
						gx[b] = 1;
						gy[b] = 0;
						placed[b] = true;
						grid_occ[3001][3000] = b;
						gx[c] = 1;
						gy[c] = 1;
						placed[c] = true;
						grid_occ[3001][3001] = c;
						gx[d] = 0;
						gy[d] = 1;
						placed[d] = true;
						grid_occ[3000][3001] = d;
						found = true;
					}
				}
			}
		}
	}

	if (found)
		solve(4);

	return 0;
}
