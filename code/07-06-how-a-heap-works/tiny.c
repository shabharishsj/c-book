#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t useful = 0;
    size_t real = 0;

    for (int i = 0; i < 1000; i++) {
        char *p = malloc(2);

        if (p == NULL) {
            return 1;
        }
        p[0] = 'x';
        useful += 2;
        real += malloc_usable_size(p) + 8;
        free(p);
    }
    printf("useful %zu, real %zu\n", useful, real);
    return 0;
}
