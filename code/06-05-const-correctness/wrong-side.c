#include <stdio.h>

void show_all(const char *const text)
{
    while (*text != '\0') {
        printf("%c-", *text);
        text++;
    }
    printf("\n");
}

int main(void)
{
    show_all("abc");
    return 0;
}
