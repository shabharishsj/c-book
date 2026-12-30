#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* Reads "3,-4,15". Returns the number of values, or -1. */
static int read_list(const char *text, long *list, int size)
{
    int count = 0;

    for (;;) {
        char *end = NULL;
        long n = strtol(text, &end, 10);

        if (end == text || count == size) {
            return -1;
        }
        list[count] = n;
        count++;
        if (*end == '\0') {
            return count;
        }
        if (*end != ',') {
            return -1;
        }
        text = end + 1;
    }
}

int main(void)
{
    long list[3] = {0};

    assert(read_list("3,-4,15", list, 3) == 3);
    assert(list[0] == 3 && list[1] == -4 && list[2] == 15);
    assert(read_list("8", list, 3) == 1 && list[0] == 8);
    assert(read_list("", list, 3) == -1);
    assert(read_list("1,,2", list, 3) == -1);
    assert(read_list("1,2,", list, 3) == -1);
    assert(read_list("1;2", list, 3) == -1);
    assert(read_list("1,2,3,4", list, 3) == -1);
    printf("All tests passed.\n");
    return 0;
}
