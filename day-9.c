
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void solve1(char input[1000][1000], int w, int h) {
	unsigned char *dom = calloc(w * h, 1);
	int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
	unsigned char masks[] = {5, 10, 6, 12, 3, 9};
	unsigned char bits[] = {1, 2, 4, 8}, opposite[] = {4, 8, 1, 2};
	char shapes[] = {'|', '-', 'F', '7', 'L', 'J'};

	for (int y = 0; y < h; ++y)
		for (int x = 0; x < w; ++x)
			if (input[x][y] != '#') {
				dom[y * w + x] = 63;
				for (int i = 0; i < 6; ++i)
					if (input[x][y] == shapes[i])
						dom[y * w + x] = 1 << i;
			}

	bool changed;
	do {
		changed = false;
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				int p = y * w + x;
				if (!dom[p])
					continue;

				for (int i = 0; i < 6; ++i) {
					if (!(dom[p] & (1 << i)))
						continue;

					bool valid = true;
					for (int d = 0; d < 4; ++d) {
						bool connects = masks[i] & bits[d];
						int nx = x + dx[d], ny = y + dy[d];

						if (nx < 0 || nx >= w || ny < 0 || ny >= h) {
							if (connects)
								valid = false;
						} else if (input[nx][ny] == '#') {
							if (connects)
								valid = false;
						} else {
							unsigned char nd = dom[ny * w + nx];
							bool supported = false;

							for (int j = 0; j < 6; ++j)
								if ((nd & (1 << j)) &&
									connects == !!(masks[j] & opposite[d]))
									supported = true;

							if (!supported)
								valid = false;
						}

						if (!valid)
							break;
					}

					if (!valid) {
						dom[p] &= ~(1 << i);
						changed = true;
					}
				}
			}
		}
	} while (changed);

	for (int y = 0; y < h; ++y)
		for (int x = 0; x < w; ++x)
			for (int i = 0; i < 6; ++i)
				if (dom[y * w + x] == (1 << i))
					input[x][y] = shapes[i];

	free(dom);
}

bool solve2(unsigned char *dom, char input[1000][1000], int w, int h,
			int count) {
	int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
	unsigned char masks[] = {5, 10, 6, 12, 3, 9};
	unsigned char bits[] = {1, 2, 4, 8}, opposite[] = {4, 8, 1, 2};

	bool changed;
	do {
		changed = false;

		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				int p = y * w + x;
				if (input[x][y] == '#')
					continue;
				if (!dom[p])
					return false;

				for (int i = 0; i < 6; ++i) {
					if (!(dom[p] & (1 << i)))
						continue;

					bool valid = true;
					for (int d = 0; d < 4; ++d) {
						bool connects = masks[i] & bits[d];
						int nx = x + dx[d], ny = y + dy[d];

						if (nx < 0 || nx >= w || ny < 0 || ny >= h) {
							if (connects)
								valid = false;
						} else if (input[nx][ny] == '#') {
							if (connects)
								valid = false;
						} else {
							unsigned char nd = dom[ny * w + nx];
							bool supported = false;

							for (int j = 0; j < 6; ++j)
								if ((nd & (1 << j)) &&
									connects == !!(masks[j] & opposite[d]))
									supported = true;

							if (!supported)
								valid = false;
						}

						if (!valid)
							break;
					}

					if (!valid) {
						dom[p] &= ~(1 << i);
						changed = true;
					}
				}

				if (!dom[p])
					return false;
			}
		}
	} while (changed);

	int n = w * h;
	int *parent = malloc(n * sizeof(int));
	int *sizes = malloc(n * sizeof(int));
	int *degree = calloc(n, sizeof(int));
	int *closed = calloc(n, sizeof(int));
	int branch = -1, best = 7;

	for (int i = 0; i < n; ++i) {
		parent[i] = i;
		sizes[i] = 1;

		if (dom[i]) {
			int choices = __builtin_popcount((unsigned int)dom[i]);

			if (choices > 1 && choices < best) {
				best = choices;
				branch = i;
			}

			unsigned char forced = 15;
			for (int j = 0; j < 6; ++j)
				if (dom[i] & (1 << j))
					forced &= masks[j];

			degree[i] = __builtin_popcount((unsigned int)forced);

			if (degree[i] > 2) {
				free(parent);
				free(sizes);
				free(degree);
				free(closed);
				return false;
			}
		}
	}

	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			int p = y * w + x;
			if (!dom[p])
				continue;

			unsigned char forced = 15;
			for (int j = 0; j < 6; ++j)
				if (dom[p] & (1 << j))
					forced &= masks[j];

			int neighbours[] = {x + 1 < w ? p + 1 : -1, y + 1 < h ? p + w : -1};
			unsigned char directions[] = {2, 4};

			for (int k = 0; k < 2; ++k) {
				int q = neighbours[k];
				if (q < 0 || !(forced & directions[k]))
					continue;

				int a = p, b = q;
				while (parent[a] != a)
					a = parent[a];
				while (parent[b] != b)
					b = parent[b];

				if (a != b) {
					if (sizes[a] < sizes[b]) {
						int t = a;
						a = b;
						b = t;
					}

					parent[b] = a;
					sizes[a] += sizes[b];
				}
			}
		}
	}

	for (int i = 0; i < n; ++i) {
		if (!dom[i])
			continue;

		int r = i;
		while (parent[r] != r)
			r = parent[r];

		if (degree[i] == 2)
			++closed[r];
	}

	for (int i = 0; i < n; ++i) {
		if (!dom[i])
			continue;

		int r = i;
		while (parent[r] != r)
			r = parent[r];

		if (closed[r] == sizes[r] && sizes[r] < count) {
			free(parent);
			free(sizes);
			free(degree);
			free(closed);
			return false;
		}
	}

	free(parent);
	free(sizes);
	free(degree);
	free(closed);

	if (branch < 0)
		return true;

	unsigned char choices = dom[branch];

	for (int i = 0; i < 6; ++i) {
		if (!(choices & (1 << i)))
			continue;

		unsigned char *next = malloc(n);
		memcpy(next, dom, n);
		next[branch] = 1 << i;

		if (solve2(next, input, w, h, count)) {
			memcpy(dom, next, n);
			free(next);
			return true;
		}

		free(next);
	}

	return false;
}

int main(int argc, char **argv) {
	FILE *fptr = fopen(argv[1], "r");
	char input[1000][1000] = {0};
	int x = 0, y = 0, width = 0;

	for (int ch; (ch = fgetc(fptr)) != EOF;) {
		if (ch == '\n') {
			if (x) {
				if (x > width)
					width = x;
				x = 0;
				++y;
			}
		} else if (ch != '\r') {
			input[x++][y] = ch;
		}
	}

	if (x) {
		if (x > width)
			width = x;
		++y;
	}

	int height = y, count = 0;

	for (y = 0; y < height; ++y)
		for (x = 0; x < width; ++x)
			if (input[x][y] != '#')
				++count;

	if (argv[2][0] == '1') {
		solve1(input, width, height);
	} else {
		int n = width * height;
		unsigned char *dom = calloc(n, 1);
		char shapes[] = {'|', '-', 'F', '7', 'L', 'J'};

		for (y = 0; y < height; ++y) {
			for (x = 0; x < width; ++x) {
				if (input[x][y] == '#')
					continue;

				dom[y * width + x] = 63;

				for (int i = 0; i < 6; ++i)
					if (input[x][y] == shapes[i])
						dom[y * width + x] = 1 << i;
			}
		}

		solve2(dom, input, width, height, count);

		for (y = 0; y < height; ++y)
			for (x = 0; x < width; ++x)
				for (int i = 0; i < 6; ++i)
					if (dom[y * width + x] == (1 << i))
						input[x][y] = shapes[i];

		free(dom);
	}

	unsigned long long total = 0;

	for (y = 0; y < height; ++y) {
		for (x = 0; x < width; ++x) {
			int base = 0;

			switch (input[x][y]) {
			case '|':
				base = 2;
				break;
			case '-':
				base = 3;
				break;
			case 'F':
				base = 5;
				break;
			case '7':
				base = 7;
				break;
			case 'L':
				base = 11;
				break;
			case 'J':
				base = 13;
				break;
			}

			total += (unsigned long long)base * (1 + y + 1000 * x);
		}
	}

	printf("%llu\n", total);
	fclose(fptr);
}
