#include <stdio.h>

void print_fields(const char *line, char separator)
{
    const char *start = line;
    const char *p = line;

    while (*p != '\0') {
        if (*p == separator) {
            printf("[%.*s]\n", (int)(p - start), start);
            start = p + 1;
        }
        p++;
    }
    printf("[%.*s]\n", (int)(p - start), start);    /* the last field */
}

int main(void)
{
    print_fields("red;green;;blue", ';');
    print_fields("", ';');
    return 0;
}
