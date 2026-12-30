#include <stdio.h>

int main(void)
{
    FILE *where = stderr;

    printf("stderr is a pointer to something with %zu bytes\n", sizeof *where);
    return 0;
}
