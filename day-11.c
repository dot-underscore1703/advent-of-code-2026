#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	bool is_acc_first;
	bool has_acc_rhs;
	char op;
	int64_t num;
	bool has_cond;
	char cond_op[3];
	int64_t cond_num;
} Instruction;

typedef struct {
	int64_t low;
	int64_t high;
} Interval;

static inline int64_t max64(int64_t a, int64_t b) { return a > b ? a : b; }
static inline int64_t min64(int64_t a, int64_t b) { return a < b ? a : b; }

int cmp_interval(const void *a, const void *b) {
	const Interval *ia = (const Interval *)a;
	const Interval *ib = (const Interval *)b;
	if (ia->low != ib->low)
		return (ia->low > ib->low) - (ia->low < ib->low);
	return (ia->high > ib->high) - (ia->high < ib->high);
}

size_t normalize_intervals(Interval *arr, size_t n) {
	if (n == 0)
		return 0;
	qsort(arr, n, sizeof(Interval), cmp_interval);
	size_t out = 0;
	for (size_t i = 1; i < n; i++) {
		if (arr[i].low <= arr[out].high + 1) {
			arr[out].high = max64(arr[out].high, arr[i].high);
		} else {
			arr[++out] = arr[i];
		}
	}
	return out + 1;
}

bool intersect_cond(Interval iv, const Instruction *inst, bool want_true,
					Interval *out) {
	if (!inst->has_cond) {
		if (!want_true)
			return false;
		*out = iv;
		return iv.low <= iv.high;
	}

	int64_t c = inst->cond_num;
	int64_t lo = iv.low, hi = iv.high;

	if (strcmp(inst->cond_op, "<") == 0) {
		if (want_true)
			hi = min64(hi, c - 1);
		else
			lo = max64(lo, c);
	} else if (strcmp(inst->cond_op, "<=") == 0) {
		if (want_true)
			hi = min64(hi, c);
		else
			lo = max64(lo, c + 1);
	} else if (strcmp(inst->cond_op, ">") == 0) {
		if (want_true)
			lo = max64(lo, c + 1);
		else
			hi = min64(hi, c);
	} else if (strcmp(inst->cond_op, ">=") == 0) {
		if (want_true)
			lo = max64(lo, c);
		else
			hi = min64(hi, c - 1);
	}

	if (lo > hi)
		return false;
	out->low = lo;
	out->high = hi;
	return true;
}

void push_iv(Interval **arr, size_t *n, size_t *cap, Interval iv) {
	if (iv.low > iv.high)
		return;
	if (*n == *cap) {
		*cap = *cap ? *cap * 2 : 64;
		*arr = realloc(*arr, *cap * sizeof(Interval));
	}
	(*arr)[(*n)++] = iv;
}

int64_t run_forward(const Instruction *prog, size_t count, int64_t acc) {
	for (size_t i = 0; i < count; i++) {
		bool cond = true;
		if (prog[i].has_cond) {
			int64_t c = prog[i].cond_num;
			if (strcmp(prog[i].cond_op, "<") == 0)
				cond = acc < c;
			else if (strcmp(prog[i].cond_op, "<=") == 0)
				cond = acc <= c;
			else if (strcmp(prog[i].cond_op, ">") == 0)
				cond = acc > c;
			else if (strcmp(prog[i].cond_op, ">=") == 0)
				cond = acc >= c;
		}
		if (cond) {
			if (!prog[i].has_acc_rhs)
				acc = prog[i].num;
			else if (prog[i].op == '+')
				acc = acc + prog[i].num;
			else if (prog[i].is_acc_first)
				acc = acc - prog[i].num;
			else
				acc = prog[i].num - acc;
		}
	}
	return acc;
}

int main(int argc, char **argv) {
	if (argc < 2) {
		fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
		return 1;
	}
	FILE *fptr = fopen(argv[1], "r");
	if (!fptr) {
		perror("fopen");
		return 1;
	}

	Instruction *prog = NULL;
	size_t count = 0, cap = 0;
	char line[256];

	while (fgets(line, sizeof(line), fptr)) {
		Instruction inst = {0};
		char cond_part[128] = {0};
		char *if_ptr = strstr(line, " if ");
		if (if_ptr) {
			*if_ptr = '\0';
			strncpy(cond_part, if_ptr + 4, sizeof(cond_part) - 1);
			char var[32];
			long long cnum;
			if (sscanf(cond_part, "%31s %2s %lld", var, inst.cond_op, &cnum) ==
				3) {
				inst.has_cond = true;
				inst.cond_num = (int64_t)cnum;
			}
		}

		char *eq = strchr(line, '=');
		if (!eq)
			continue;
		char *rhs = eq + 1;
		while (*rhs == ' ')
			rhs++;

		long long a, b;
		char op;
		if (sscanf(rhs, "acc %c %lld", &op, &b) == 2) {
			inst.has_acc_rhs = true;
			inst.is_acc_first = true;
			inst.op = op;
			inst.num = (int64_t)b;
		} else if (sscanf(rhs, "%lld %c acc", &a, &op) == 2) {
			inst.has_acc_rhs = true;
			inst.is_acc_first = false;
			inst.op = op;
			inst.num = (int64_t)a;
		} else if (sscanf(rhs, "%lld", &a) == 1) {
			inst.has_acc_rhs = false;
			inst.num = (int64_t)a;
		} else {
			fprintf(stderr, "Unparsed line: %s\n", line);
			continue;
		}

		if (count == cap) {
			cap = cap ? cap * 2 : 64;
			prog = realloc(prog, cap * sizeof(Instruction));
		}
		prog[count++] = inst;
	}
	fclose(fptr);

	// Target output value (2026)
	int64_t target = 2026;
	Interval *cur = malloc(sizeof(Interval));
	cur[0] = (Interval){target, target};
	size_t cur_n = 1;

	const int64_t INF = 4000000000000000000LL;

	for (int i = (int)count - 1; i >= 0; i--) {
		const Instruction *inst = &prog[i];
		Interval *next = NULL;
		size_t next_n = 0, next_cap = 0;

		for (size_t j = 0; j < cur_n; j++) {
			Interval iv = cur[j];

			// Branch 1: Condition FALSE -> acc unchanged
			Interval false_iv;
			if (intersect_cond(iv, inst, false, &false_iv)) {
				push_iv(&next, &next_n, &next_cap, false_iv);
			}

			// Branch 2: Condition TRUE -> invert operation
			Interval pre;
			bool valid_pre = true;
			if (!inst->has_acc_rhs) {
				if (inst->num >= iv.low && inst->num <= iv.high) {
					pre = (Interval){-INF, INF};
				} else {
					valid_pre = false;
				}
			} else if (inst->op == '+') {
				pre = (Interval){iv.low - inst->num, iv.high - inst->num};
			} else if (inst->is_acc_first) {
				pre = (Interval){iv.low + inst->num, iv.high + inst->num};
			} else {
				pre = (Interval){inst->num - iv.high, inst->num - iv.low};
			}

			if (valid_pre) {
				Interval true_iv;
				if (intersect_cond(pre, inst, true, &true_iv)) {
					push_iv(&next, &next_n, &next_cap, true_iv);
				}
			}
		}

		free(cur);
		cur = next;
		cur_n = normalize_intervals(cur, next_n);
	}

	uint64_t total_values = 0;
	int64_t total_sum = 0;
	int64_t min_val = INT64_MAX;
	int64_t max_val = INT64_MIN;
	int64_t min_positive = INT64_MAX;

	for (size_t i = 0; i < cur_n; i++) {
		printf("Range %zu: [%lld, %lld]\n", i, (long long)cur[i].low,
			   (long long)cur[i].high);
		uint64_t len = (uint64_t)(cur[i].high - cur[i].low + 1);
		total_values += len;

		if (len <= 1000) {
			for (int64_t x = cur[i].low; x <= cur[i].high; x++) {
				int64_t res = run_forward(prog, count, x);
				printf("  x = %lld -> forward = %lld %s\n", (long long)x,
					   (long long)res,
					   (res == target ? "[OK]" : "[MISMATCH!]"));
				total_sum += x;
				if (x < min_val)
					min_val = x;
				if (x > max_val)
					max_val = x;
				if (x > 0 && x < min_positive)
					min_positive = x;
			}
		}
	}

	printf("\n--- Summary ---\n");
	printf("Total count      : %llu\n", (unsigned long long)total_values);
	if (total_values > 0 && total_values <= 1000) {
		printf("Sum of all valid : %lld\n", (long long)total_sum);
		printf("Minimum valid    : %lld\n", (long long)min_val);
		printf("Maximum valid    : %lld\n", (long long)max_val);
		if (min_positive != INT64_MAX)
			printf("Min positive (>0): %lld\n", (long long)min_positive);
	}

	free(cur);
	free(prog);
	return 0;
}
