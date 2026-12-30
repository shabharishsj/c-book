#include <stdio.h>

static const char help[] = {
#embed "help.txt"
    , '\0'
};

int main(void)
{
    printf("%s", help);
    printf("%zu bytes\n", sizeof help);
    return 0;
}
