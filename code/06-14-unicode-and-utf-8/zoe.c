#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *names[] = {"Zoe", "Zoë", "李", "😀"};

    for (size_t i = 0; i < 4; i++) {
        printf("%s: %zu bytes:", names[i], strlen(names[i]));
        for (const char *p = names[i]; *p != '\0'; p++) {
            printf(" %02x", (unsigned int)(unsigned char)*p);
        }
        printf("\n");
    }
    return 0;
}
