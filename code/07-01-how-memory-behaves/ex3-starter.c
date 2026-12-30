#include <stdio.h>

const char *full_name(const char *first, const char *last)
{
    char name[40];

    snprintf(name, sizeof name, "%s %s", first, last);
    return name;
}

int main(void)
{
    const char *a = full_name("Ada", "Lovelace");
    const char *b = full_name("Alan", "Turing");

    printf("%s\n%s\n", a == NULL ? "?" : a, b == NULL ? "?" : b);
    return 0;
}
