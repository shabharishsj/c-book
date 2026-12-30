#include <stdio.h>

int main(void)
{
    const char *colours[] = {
        "red",
        "green"
        "blue",
        "yellow"
    };

    printf("%zu colours\n", sizeof colours / sizeof colours[0]);
    printf("%s\n", colours[1]);
    return 0;
}
