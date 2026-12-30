#include <stdio.h>

int main(void)
{
    char box[] = "north";
    const char *sign = "north";

    printf("%zu %zu\n", sizeof box, sizeof sign);

    box[0] = 'N';
    sign = "south";
    printf("%s %s\n", box, sign);
    return 0;
}
