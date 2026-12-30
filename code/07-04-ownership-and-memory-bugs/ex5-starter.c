#include <stdio.h>
#include <stdlib.h>

void *my_malloc(size_t size, int line);
void my_free(void *p, int line);
void report(void);

int main(void)
{
    int *a = my_malloc(4, __LINE__);
    char *b = my_malloc(20, __LINE__);
    double *c = my_malloc(8, __LINE__);

    my_free(a, __LINE__);
    my_free(a, __LINE__);
    my_free(c, __LINE__);
    (void)b;
    report();
    return 0;
}
