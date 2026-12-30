#include <stdio.h>

/* BROKEN - do not copy */
static const char help[] = {
#embed "help.txt"
};

int main(void)
{
    printf("%s", help);
    return 0;
}
