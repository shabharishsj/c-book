/* BROKEN - do not copy */
#include <stdio.h>
#include <string.h>

/* Removes every "../" from the name. */
static void clean(char *name)
{
    char *found = strstr(name, "../");

    while (found != NULL) {
        memmove(found, found + 3, strlen(found + 3) + 1);
        found = strstr(found, "../");
    }
}

int main(void)
{
    char a[] = "../passwords.txt";
    char b[] = "....//passwords.txt";

    clean(a);
    clean(b);
    printf("logs/%s\n", a);
    printf("logs/%s\n", b);
    return 0;
}
