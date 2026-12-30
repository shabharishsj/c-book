#include <stdio.h>

int main(void)
{
    char box[] = "Hello";
    const char *sign = "Hello";

    box[0] = 'J';
    printf("%s\n", box);

    printf("%s\n", sign);
    sign = "Goodbye";
    printf("%s\n", sign);
    return 0;
}
