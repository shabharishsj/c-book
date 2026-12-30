#include <stdio.h>

int main(void)
{
    char *text = "Hello";    /* the const is missing */

    printf("one moment\n");
    text[0] = 'J';
    printf("%s\n", text);
    return 0;
}
