#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const size_t sizes[] = {1, 8, 24, 25, 40, 41, 100};

    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        void *a = malloc(sizes[i]);
        void *b = malloc(sizes[i]);

        if (a == NULL || b == NULL) {
            return 1;
        }

        uintptr_t first = (uintptr_t)a;
        uintptr_t second = (uintptr_t)b;
        uintptr_t distance = second > first ? second - first : first - second;

        printf("malloc(%3zu) takes %ju\n", sizes[i], (uintmax_t)distance);
        /* not given back, so that the next pair gets fresh memory */
    }
    return 0;
}
