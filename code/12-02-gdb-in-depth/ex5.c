#include <stdio.h>
#include <stdlib.h>

#define ROOM 8

struct call {
    const char *name;
    int value;
};

static struct call calls[ROOM];
static int depth = 0;

static void enter(const char *name, int value)
{
    if (depth < ROOM) {
        calls[depth] = (struct call){name, value};
    }
    depth++;
}

static void leave(void)
{
    depth--;
}

static void print_calls(void)
{
    int stored = depth < ROOM ? depth : ROOM;

    if (depth > stored) {
        printf("(%d calls not stored)\n", depth - stored);
    }
    for (int i = stored - 1; i >= 0; i--) {
        printf("#%d %s (%d)\n", depth - 1 - i, calls[i].name, calls[i].value);
    }
}

static long factorial(int n)
{
    enter("factorial", n);
    if (n == 1) {
        print_calls();
        leave();
        return 1;
    }

    long result = n * factorial(n - 1);

    leave();
    return result;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long n = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (n < 1 || n > 20 || *end != '\0') {
        fprintf(stderr, "Usage: ex5 N\n");
        return 2;
    }
    enter("main", 0);

    long result = factorial((int)n);

    printf("%ld\n", result);
    printf("depth at the end: %d\n", depth);
    return 0;
}
