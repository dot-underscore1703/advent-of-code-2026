
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum OpType {
    OP_APPEND,
    OP_MUL,
    OP_DIV,
    OP_REP,
    OP_OCT,
    OP_BKSP,
    OP_END
} OpType;

typedef struct Button {
    OpType type;
    uint64_t a;
    uint64_t b;
} Button;

uint64_t results[10000];
size_t result_count = 0;

void add_result(uint64_t value) {
    for (size_t i = 0; i < result_count; ++i) {
        if (results[i] == value)
            return;
    }

    results[result_count++] = value;
}

uint64_t execute(uint64_t start, Button button) {
    switch (button.type) {
    case OP_APPEND:
        if (start > (9999 - button.a) / 10)
            return start;
        start = start * 10 + button.a;
        break;

    case OP_MUL:
        if (button.a != 0 && start > 9999 / button.a)
            return start;
        start *= button.a;
        break;

    case OP_DIV:
        start /= button.a;
        break;

    case OP_REP: {
        uint64_t result = 0;
        uint64_t multiplier = 1;

        do {
            uint64_t digit = start % 10;

            if (digit == button.a)
                digit = button.b;

            result += digit * multiplier;
            start /= 10;
            multiplier *= 10;
        } while (start > 0);

        return result;
    }

    case OP_OCT: {
        char oct[32];
        snprintf(oct, sizeof(oct), "%llo",
                 (unsigned long long)start);

        uint64_t result = strtoull(oct, NULL, 10);
        return result > 9999 ? start : result;
    }

    case OP_BKSP:
        start /= 10;
        break;

    case OP_END:
        return start;
    }

    return start;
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

    char buffer[256];

    char *result = fgets(buffer, sizeof(buffer), fptr);
    if (!result) {
        printf("Error reading from file.");
        fclose(fptr);
        return 1;
    }

    fclose(fptr);

    char *cursor = buffer;

    Button buttons[128];
    size_t written = 0;

    while ((cursor = strchr(cursor, '[')) != NULL) {
        char *start = cursor + 1;
        char *end = strchr(start, ']');
        if (!end)
            break;

        *end = '\0';

        char *arrow = strstr(start, "->");
        if (arrow != NULL) {
            *arrow = '\0';
            char *from = start;
            char *to = arrow + 2;
            buttons[written++] = (Button){OP_REP, atoi(from), atoi(to)};

            cursor = end + 1;
            continue;
        }

        switch (start[0]) {
        case '*':
            buttons[written++] = (Button){OP_MUL, atoi(start + 1), 0};
            cursor = end + 1;
            continue;

        case '/':
            buttons[written++] = (Button){OP_DIV, atoi(start + 1), 0};
            cursor = end + 1;
            continue;
        }

        if (strcmp(start, "bksp") == 0) {
            buttons[written++] = (Button){OP_BKSP, 0, 0};
        } else if (strcmp(start, "oct") == 0) {
            buttons[written++] = (Button){OP_OCT, 0, 0};
        } else {
            buttons[written++] = (Button){OP_APPEND, atoi(start), 0};
        }

        cursor = end + 1;
    }

    buttons[written] = (Button){OP_END, 0, 0};

    if (strcmp("1", argv[2]) == 0) {
        for (int i = 0; buttons[i].type != OP_END; ++i) {
            uint64_t a = execute(0, buttons[i]);
            add_result(a);

            for (int j = 0; buttons[j].type != OP_END; ++j) {
                uint64_t b = execute(a, buttons[j]);
                add_result(b);

                for (int y = 0; buttons[y].type != OP_END; ++y) {
                    uint64_t c = execute(b, buttons[y]);
                    add_result(c);
                }
            }
        }
    } else {
        memset(results, 0, sizeof(results));
        results[0] = 1;

        bool changed;
        do {
            changed = false;

            for (int n = 0; n < 10000; ++n) {
                if (!results[n])
                    continue;

                for (int i = 0; buttons[i].type != OP_END; ++i) {
                    uint64_t v = execute(n, buttons[i]);

                    if (v <= 9999 && !results[v])
                        results[v] = changed = true;
                }
            }
        } while (changed);

        result_count = 10000;
    }

    uint64_t res = 0;

    if (strcmp("1", argv[2]) == 0) {
        for (size_t i = 0; i < result_count; ++i)
            res += results[i];
    } else {
        for (int i = 0; i < 10000; ++i)
            if (results[i])
                res += i;
    }

    printf("Answer: %llu\n", (unsigned long long)res);
    return 0;
}

