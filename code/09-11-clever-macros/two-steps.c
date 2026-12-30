#include <stdio.h>

#define VERSION 42
#define TEXT_DIRECT(x) #x
#define TEXT(x) TEXT_DIRECT(x)

int main(void)
{
    printf("%s\n", TEXT_DIRECT(VERSION));
    printf("%s\n", TEXT(VERSION));
    return 0;
}
