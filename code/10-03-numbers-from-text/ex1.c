#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "20x10";
    long a = strtol(text, &end, 10);

    if (*end != 'x') {
        printf("no x\n");
        return 1;
    }

    long b = strtol(end + 1, NULL, 10);

    printf("%ld times %ld is %ld\n", a, b, a * b);
    return 0;
}
