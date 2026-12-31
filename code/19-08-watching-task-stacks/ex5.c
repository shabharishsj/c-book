#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FUNCTIONS = 100, CALLS = 300, NAME = 24 };

struct function {
    char name[NAME];
    long bytes;                                 /* -1: not known */
    long depth;                                 /* -1: not calculated yet */
    int deepest;                                /* this call is the deepest, or -1 */
    bool on_the_way;
};

static struct function functions[FUNCTIONS];
static int function_count;
static int calls[CALLS][2];
static int call_count;

/* The index of the function, also of a new one. -1: too many, or too long. */
static int find(const char *name)
{
    for (int i = 0; i < function_count; i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return i;
        }
    }
    if (function_count == FUNCTIONS || strlen(name) >= NAME) {
        return -1;
    }

    struct function *f = &functions[function_count];

    snprintf(f->name, NAME, "%s", name);
    f->bytes = -1;
    f->depth = -1;
    f->deepest = -1;
    function_count++;
    return function_count - 1;
}

static bool parse(const char *line)
{
    char a[NAME + 1] = "";
    char b[NAME + 1] = "";
    char rest[2] = "";
    long bytes = 0;

    if (sscanf(line, "%24s > %24s %1s", a, b, rest) == 2) {
        int from = find(a);
        int to = find(b);

        if (from < 0 || to < 0 || call_count == CALLS) {
            return false;
        }
        calls[call_count][0] = from;
        calls[call_count][1] = to;
        call_count++;
        return true;
    }
    if (sscanf(line, "%24s %ld %1s", a, &bytes, rest) == 2 && bytes >= 0 && bytes <= 1000000) {
        int k = find(a);

        if (k < 0 || functions[k].bytes >= 0) {
            return false;
        }
        functions[k].bytes = bytes;
        return true;
    }
    return false;
}

/* The depth from function k on. Ends the program if there is none. */
static long depth(int k)
{
    struct function *f = &functions[k];
    long most = -1;

    if (f->on_the_way) {
        fprintf(stderr, "recursion: %s\n", f->name);
        exit(1);
    }
    if (f->bytes < 0) {
        fprintf(stderr, "unknown: %s\n", f->name);
        exit(1);
    }
    if (f->depth >= 0) {
        return f->depth;
    }
    f->on_the_way = true;
    for (int i = 0; i < call_count; i++) {
        if (calls[i][0] == k) {
            long d = depth(calls[i][1]);

            if (d > most) {
                most = d;
                f->deepest = calls[i][1];
            }
        }
    }
    f->on_the_way = false;
    f->depth = f->bytes + (most > 0 ? most : 0);
    return f->depth;
}

int main(int argc, char *argv[])
{
    char line[200];

    if (argc != 2 || strlen(argv[1]) >= NAME) {
        fprintf(stderr, "Usage: ex5 TASK\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }

    int task = find(argv[1]);

    if (task < 0) {
        fprintf(stderr, "unknown: %s\n", argv[1]);
        return 1;
    }

    long bytes = depth(task);

    printf("%s", functions[task].name);
    for (int k = functions[task].deepest; k >= 0; k = functions[k].deepest) {
        printf(" > %s", functions[k].name);
    }
    printf("\n%ld bytes, %ld words\n", bytes, (bytes + 3) / 4);
    return 0;
}
