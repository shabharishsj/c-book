#include <stdio.h>
#include <string.h>

enum { SIZE = 10 };

static char stack[SIZE + 1];

static int left(void)
{
    int n = 0;

    while (n < SIZE && stack[n] == '.') {
        n++;
    }
    return n;
}

/* A function that uses so many bytes, and returns. */
static void call(int bytes, char mark)
{
    memset(stack + SIZE - bytes, mark, (size_t)bytes);
}

int main(void)
{
    const int calls[] = {3, 6, 2, 9};

    memset(stack, '.', SIZE);
    for (int i = 0; i < 4; i++) {
        call(calls[i], (char)('a' + i));
        printf("%s left %d\n", stack, left());
    }
    return 0;
}
