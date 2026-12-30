#include <stdio.h>
#include <string.h>

int main(void)
{
    char s[12] = "0123456789";

    memmove(s + 2, s, 5);
    printf("%s\n", s);
    memset(s + 7, '*', 2);
    printf("%s\n", s);
    memcpy(s, "AB\0CD", 5);
    printf("%s\n", s);
    printf("%s\n", s + 3);
    return 0;
}
