#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    const char *text = "20x10";
    long a = strtol(text, &end, 10);

    printf("%ld [%s]\n", a, end);

    long b = strtol(end, NULL, 10);

    printf("%ld\n", b);
    return 0;
}
