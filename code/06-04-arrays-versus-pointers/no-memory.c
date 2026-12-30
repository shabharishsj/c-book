#include <stdio.h>

int main(void)
{
    char *name;

    name[0] = 'A';
    name[1] = '\0';
    printf("%s\n", name);
    return 0;
}
