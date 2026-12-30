#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *p = malloc(sizeof *p);

    if (p == NULL) {
        return 1;
    }
    printf("%s\n", *p == 12345 ? "what a coincidence" : "something else");
    free(p);
    return 0;
}
