
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum NodeType { NODE_EMPTY, NODE_START, NODE_END } NodeType;

typedef struct Node {
	NodeType type;
	int x;
	int y;
	struct Node **next;
} Node;

char mazes[5][1000][1000] = {0};
Node *maze_nodes[5] = {0};

int main(int argc, char **argv) {
	if (argc != 3 || (strcmp(argv[2], "1") && strcmp(argv[2], "2"))) {
		fprintf(stderr, "Usage: %s <input> <1|2>\n", argv[0]);
		return 1;
	}

	int part = atoi(argv[2]);

	FILE *fptr = fopen(argv[1], "r");
	if (!fptr) {
		perror("fopen");
		return 1;
	}

	int widths[5] = {0};
	int heights[5] = {0};
	char line[2048];

	int m = 0;
	int y = 0;

	while (fgets(line, sizeof(line), fptr)) {
		int len = strcspn(line, "\r\n");
		line[len] = '\0';

		if (len == 0) {
			if (y > 0) {
				++m;
				y = 0;
			}

			if (m >= 5)
				break;

			continue;
		}

		if (m >= 5 || len >= 1000 || y >= 1000) {
			fprintf(stderr, "Input exceeds maze limits\n");
			fclose(fptr);
			return 1;
		}

		for (int x = 0; x < len; ++x)
			mazes[m][x][y] = line[x];

		widths[m] = len;
		heights[m] = ++y;
	}

	fclose(fptr);

	unsigned long long product = 1;

	for (int m = 0; m < 5; ++m) {
		int width = widths[m];
		int height = heights[m];

		if (!width || !height)
			continue;

		int cells = width * height;

		Node **nodes = calloc(cells, sizeof(Node *));
		Node **starts = calloc(cells, sizeof(Node *));
		Node **ends = calloc(cells, sizeof(Node *));

		if (!nodes || !starts || !ends) {
			perror("calloc");
			return 1;
		}

		int start_count = 0;
		int end_count = 0;

		/*
		 * Create graph nodes.
		 */

		for (int x = 0; x < width; ++x) {
			for (int y = 0; y < height; ++y) {
				char tile = mazes[m][x][y];

				if (tile == '#' || tile == '\0')
					continue;

				Node *node = calloc(1, sizeof(Node));

				if (!node) {
					perror("calloc");
					return 1;
				}

				node->x = x;
				node->y = y;
				node->next = calloc(5, sizeof(Node *));

				if (!node->next) {
					perror("calloc");
					return 1;
				}

				if (tile == '@') {
					node->type = NODE_START;
					starts[start_count++] = node;
				} else if (tile == 'S') {
					node->type = NODE_END;
					ends[end_count++] = node;
				} else {
					node->type = NODE_EMPTY;
				}

				nodes[x * height + y] = node;

				if (!maze_nodes[m])
					maze_nodes[m] = node;
			}
		}

		/*
		 * Connect graph nodes.
		 */

		for (int x = 0; x < width; ++x) {
			for (int y = 0; y < height; ++y) {
				Node *node = nodes[x * height + y];

				if (!node)
					continue;

				int i = 0;

				if (x > 0 && nodes[(x - 1) * height + y])
					node->next[i++] = nodes[(x - 1) * height + y];

				if (x + 1 < width && nodes[(x + 1) * height + y])
					node->next[i++] = nodes[(x + 1) * height + y];

				if (y > 0 && nodes[x * height + y - 1])
					node->next[i++] = nodes[x * height + y - 1];

				if (y + 1 < height && nodes[x * height + y + 1])
					node->next[i++] = nodes[x * height + y + 1];
			}
		}

		if (start_count == 0 || start_count > end_count) {
			fprintf(stderr, "Invalid robot/shelter count in maze %d\n", m + 1);
			return 1;
		}

		long long minimum = -1;

		if (part == 1) {
			/*
			 * PART 1: shortest path distances followed
			 * by minimum-cost bipartite assignment.
			 */

			int *cost = malloc((size_t)start_count * end_count * sizeof(int));
			int *dist = malloc((size_t)cells * sizeof(int));
			Node **queue = malloc((size_t)cells * sizeof(Node *));

			if (!cost || !dist || !queue) {
				perror("malloc");
				return 1;
			}

			for (int i = 0; i < start_count; ++i) {
				for (int j = 0; j < cells; ++j)
					dist[j] = -1;

				int head = 0;
				int tail = 0;

				Node *start = starts[i];
				int start_index = start->x * height + start->y;

				queue[tail++] = start;
				dist[start_index] = 0;

				while (head < tail) {
					Node *node = queue[head++];
					int d = dist[node->x * height + node->y];

					for (int j = 0; node->next[j]; ++j) {
						Node *next = node->next[j];
						int index = next->x * height + next->y;

						if (dist[index] != -1)
							continue;

						dist[index] = d + 1;
						queue[tail++] = next;
					}
				}

				for (int j = 0; j < end_count; ++j) {
					int index = ends[j]->x * height + ends[j]->y;

					cost[i * end_count + j] =
						dist[index] == -1 ? 100000000 : dist[index];
				}
			}

			free(dist);
			free(queue);

			int n = start_count;
			int s = end_count;

			long long *u = calloc(n + 1, sizeof(long long));
			long long *v = calloc(s + 1, sizeof(long long));
			int *p = calloc(s + 1, sizeof(int));
			int *way = calloc(s + 1, sizeof(int));
			long long *minv = malloc((s + 1) * sizeof(long long));
			bool *used = malloc((s + 1) * sizeof(bool));

			if (!u || !v || !p || !way || !minv || !used) {
				perror("malloc");
				return 1;
			}

			const long long INF = LLONG_MAX / 4;

			for (int i = 1; i <= n; ++i) {
				p[0] = i;

				int j0 = 0;

				for (int j = 0; j <= s; ++j) {
					minv[j] = INF;
					used[j] = false;
				}

				do {
					used[j0] = true;

					int i0 = p[j0];
					long long delta = INF;
					int j1 = 0;

					for (int j = 1; j <= s; ++j) {
						if (used[j])
							continue;

						long long cur = (long long)cost[(i0 - 1) * s + j - 1] -
										u[i0] - v[j];

						if (cur < minv[j]) {
							minv[j] = cur;
							way[j] = j0;
						}

						if (minv[j] < delta) {
							delta = minv[j];
							j1 = j;
						}
					}

					for (int j = 0; j <= s; ++j) {
						if (used[j]) {
							u[p[j]] += delta;
							v[j] -= delta;
						} else {
							minv[j] -= delta;
						}
					}

					j0 = j1;

				} while (p[j0] != 0);

				do {
					int j1 = way[j0];
					p[j0] = p[j1];
					j0 = j1;
				} while (j0 != 0);
			}

			minimum = 0;

			for (int j = 1; j <= s; ++j) {
				if (!p[j])
					continue;

				int d = cost[(p[j] - 1) * s + j - 1];

				if (d >= 100000000) {
					fprintf(stderr, "No valid assignment in maze %d\n", m + 1);
					return 1;
				}

				minimum += d;
			}

			free(cost);
			free(u);
			free(v);
			free(p);
			free(way);
			free(minv);
			free(used);

		} else {
			/*
			 * PART 2: IDA*
			 *
			 * Memory usage is bounded by:
			 *   - the current DFS path
			 *   - a fixed-size transposition table
			 *
			 * Robots are indistinguishable for state
			 * representation, so positions are sorted.
			 */

			if (start_count > 16) {
				fprintf(stderr, "Part 2 supports at most 16 robots\n");
				return 1;
			}

			struct SearchState {
				uint32_t pos[16];
				int g;
				int direction;
				int entered;
			};

			struct HashEntry {
				uint32_t pos[16];
				int g;
				uint64_t hash;
				bool used;
			};

			const size_t HASH_CAPACITY = 1 << 18;

			struct HashEntry *table =
				calloc(HASH_CAPACITY, sizeof(struct HashEntry));

			if (!table) {
				perror("calloc");
				return 1;
			}

			/*
			 * Multi-source BFS from all shelters.
			 * This gives each tile its distance to the
			 * nearest shelter.
			 */

			int *nearest = malloc((size_t)cells * sizeof(int));
			int *queue = malloc((size_t)cells * sizeof(int));

			if (!nearest || !queue) {
				perror("malloc");
				return 1;
			}

			for (int i = 0; i < cells; ++i)
				nearest[i] = -1;

			int head = 0;
			int tail = 0;

			for (int i = 0; i < end_count; ++i) {
				int index = ends[i]->x * height + ends[i]->y;

				nearest[index] = 0;
				queue[tail++] = index;
			}

			while (head < tail) {
				int index = queue[head++];
				Node *node = nodes[index];

				for (int i = 0; node->next[i]; ++i) {
					Node *next = node->next[i];
					int ni = next->x * height + next->y;

					if (nearest[ni] != -1)
						continue;

					nearest[ni] = nearest[index] + 1;
					queue[tail++] = ni;
				}
			}

			free(queue);

			struct SearchState *stack =
				malloc((size_t)(cells + 2) * sizeof(struct SearchState));

			if (!stack) {
				perror("malloc");
				return 1;
			}

			struct SearchState initial = {0};

			for (int i = 0; i < start_count; ++i)
				initial.pos[i] =
					(uint32_t)(starts[i]->x * height + starts[i]->y);

			for (int i = 1; i < start_count; ++i) {
				uint32_t value = initial.pos[i];
				int j = i - 1;

				while (j >= 0 && initial.pos[j] > value) {
					initial.pos[j + 1] = initial.pos[j];
					--j;
				}

				initial.pos[j + 1] = value;
			}

			initial.g = 0;
			initial.direction = 0;
			initial.entered = 0;

			/*
			 * Search bounds increase to the smallest
			 * exceeded f = g + h value.
			 */

			int bound = 0;

			for (int i = 0; i < start_count; ++i) {
				int d = nearest[initial.pos[i]];

				if (d < 0) {
					fprintf(stderr, "Robot cannot reach any shelter\n");
					return 1;
				}

				if (d > bound)
					bound = d;
			}

			bool solved = false;
			int next_bound = INT_MAX;

			int dx[4] = {0, 0, -1, 1};
			int dy[4] = {-1, 1, 0, 0};

			while (!solved) {
				memset(table, 0, HASH_CAPACITY * sizeof(struct HashEntry));

				size_t depth = 0;
				stack[0] = initial;
				stack[0].direction = 0;
				stack[0].entered = 0;

				next_bound = INT_MAX;

				while (true) {
					struct SearchState *current = &stack[depth];

					if (!current->entered) {
						current->entered = 1;

						/*
						 * Goal test.
						 */

						bool goal = true;

						for (int i = 0; i < start_count; ++i) {
							uint32_t pos = current->pos[i];
							int x = pos / height;
							int y = pos % height;

							if (mazes[m][x][y] != 'S') {
								goal = false;
								break;
							}
						}

						if (goal) {
							minimum = current->g;
							solved = true;
							break;
						}

						/*
						 * Admissible heuristic:
						 *
						 * Every robot must reach at least
						 * one shelter. The broadcast sequence
						 * needs at least the largest of those
						 * individual distances.
						 *
						 * The average distance is also a
						 * lower bound because one instruction
						 * can move each robot by at most one
						 * tile.
						 */

						int h = 0;
						long long sum = 0;

						for (int i = 0; i < start_count; ++i) {
							int d = nearest[current->pos[i]];

							if (d < 0) {
								h = INT_MAX;
								break;
							}

							if (d > h)
								h = d;

							sum += d;
						}

						int average =
							(int)((sum + start_count - 1) / start_count);

						if (average > h)
							h = average;

						int f = current->g + h;

						if (f > bound) {
							if (f < next_bound)
								next_bound = f;

							goto backtrack;
						}

						/*
						 * Insert current state in the
						 * bounded transposition table.
						 */

						uint64_t hash = 1469598103934665603ULL;

						for (int i = 0; i < start_count; ++i) {
							hash ^= current->pos[i];
							hash *= 1099511628211ULL;
						}

						size_t slot = hash & (HASH_CAPACITY - 1);
						bool duplicate = false;

						for (size_t probe = 0; probe < HASH_CAPACITY; ++probe) {
							struct HashEntry *entry = &table[slot];

							if (!entry->used) {
								entry->used = true;
								entry->hash = hash;
								entry->g = current->g;

								for (int i = 0; i < start_count; ++i)
									entry->pos[i] = current->pos[i];

								break;
							}

							if (entry->hash == hash) {
								bool equal = true;

								for (int i = 0; i < start_count; ++i) {
									if (entry->pos[i] != current->pos[i]) {
										equal = false;
										break;
									}
								}

								if (equal) {
									if (entry->g <= current->g) {
										duplicate = true;
									} else {
										entry->g = current->g;
									}

									break;
								}
							}

							slot = (slot + 1) & (HASH_CAPACITY - 1);
						}

						if (duplicate)
							goto backtrack;
					}

					if (current->direction >= 4)
						goto backtrack;

					/*
					 * Try the next broadcast direction.
					 */

					{
						int direction = current->direction++;
						bool moving[16] = {0};
						uint32_t destination[16];

						for (int i = 0; i < start_count; ++i) {
							uint32_t pos = current->pos[i];

							int x = pos / height;
							int y = pos % height;

							int nx = x + dx[direction];
							int ny = y + dy[direction];

							destination[i] = pos;

							if (nx < 0 || nx >= width || ny < 0 || ny >= height)
								continue;

							if (!nodes[nx * height + ny])
								continue;

							destination[i] = (uint32_t)(nx * height + ny);

							moving[i] = true;
						}

						/*
						 * If multiple robots target the
						 * same tile, all involved stay.
						 */

						for (int i = 0; i < start_count; ++i) {
							if (!moving[i])
								continue;

							for (int j = i + 1; j < start_count; ++j) {
								if (!moving[j])
									continue;

								if (destination[i] == destination[j]) {
									moving[i] = false;
									moving[j] = false;
								}
							}
						}

						/*
						 * A robot cannot move into a tile
						 * occupied by a robot that stays.
						 * Repeat because blocking one robot
						 * can block another behind it.
						 */

						bool changed;

						do {
							changed = false;

							for (int i = 0; i < start_count; ++i) {
								if (!moving[i])
									continue;

								for (int j = 0; j < start_count; ++j) {
									if (i == j || moving[j])
										continue;

									if (destination[i] == current->pos[j]) {
										moving[i] = false;
										destination[i] = current->pos[i];
										changed = true;
										break;
									}
								}
							}
						} while (changed);

						struct SearchState next = {0};
						bool moved = false;

						for (int i = 0; i < start_count; ++i) {
							next.pos[i] =
								moving[i] ? destination[i] : current->pos[i];

							if (next.pos[i] != current->pos[i])
								moved = true;
						}

						if (!moved)
							continue;

						/*
						 * Canonicalise robot ordering.
						 */

						for (int i = 1; i < start_count; ++i) {
							uint32_t value = next.pos[i];
							int j = i - 1;

							while (j >= 0 && next.pos[j] > value) {
								next.pos[j + 1] = next.pos[j];
								--j;
							}

							next.pos[j + 1] = value;
						}

						next.g = current->g + 1;
						next.direction = 0;
						next.entered = 0;

						++depth;

						if (depth >= (size_t)(cells + 1)) {
							fprintf(stderr,
									"Search depth exceeds maze limit\n");
							return 1;
						}

						stack[depth] = next;
					}

					continue;

				backtrack:
					if (depth == 0)
						break;

					--depth;
				}

				if (solved)
					break;

				if (next_bound == INT_MAX) {
					fprintf(stderr, "No solution found for maze %d\n", m + 1);
					return 1;
				}

				bound = next_bound;
			}

			free(nearest);
			free(stack);
			free(table);
		}

		printf("Maze %d: %lld\n", m + 1, minimum);

		product *= (unsigned long long)minimum;

		/*
		 * Free graph.
		 */

		for (int x = 0; x < width; ++x) {
			for (int y = 0; y < height; ++y) {
				Node *node = nodes[x * height + y];

				if (!node)
					continue;

				free(node->next);
				free(node);
			}
		}

		free(nodes);
		free(starts);
		free(ends);

		maze_nodes[m] = NULL;
	}

	printf("Product: %llu\n", product);

	return 0;
}
