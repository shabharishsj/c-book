#include <stdio.h>

int main(void)
{
    char type[16] = "";
    char rest[20] = "";
    const char *p = rest;
    int stars = 0;

    printf("Declaration: ");
    if (scanf("%15s %19s", type, rest) != 2) {
        printf("I cannot read that.\n");
        return 1;
    }

    while (*p == '*') {
        stars++;
        p++;
    }
    if (*p == '\0') {
        printf("I cannot read that.\n");
        return 1;
    }

    printf("%c is ", *p);
    p++;

    if (*p == '[') {
        printf("an array of ");
        for (p++; *p != ']' && *p != '\0'; p++) {
            printf("%c", *p);
        }
        printf(" ");
    } else if (*p == '(') {
        printf("a function returning ");
    } else {
        printf("a ");
    }

    for (int i = 0; i < stars; i++) {
        printf("pointer to ");
    }
    printf("%s\n", type);
    return 0;
}
