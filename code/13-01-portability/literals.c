#include <stdio.h>

int main(void)
{
    const char *a = "rain";
    const char *b = "rain";

    printf("%s\n", a == b ? "one place" : "two places");
    return 0;
}
