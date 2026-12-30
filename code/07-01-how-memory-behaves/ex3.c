#include <stdio.h>

void full_name(char *to, size_t size, const char *first, const char *last)
{
    snprintf(to, size, "%s %s", first, last);
}

int main(void)
{
    char a[40] = "";
    char b[40] = "";

    full_name(a, sizeof a, "Ada", "Lovelace");
    full_name(b, sizeof b, "Alan", "Turing");

    printf("%s\n%s\n", a, b);
    return 0;
}
