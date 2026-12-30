#include <stdio.h>
#include <string.h>

int main(void)
{
    char name[8] = "";

    strncpy(name, "Christopher", sizeof name);
    printf("last byte: %d\n", name[sizeof name - 1]);
    return 0;
}
