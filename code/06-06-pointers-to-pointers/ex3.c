#include <stdio.h>

size_t text_length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

void find_shortest(const char *names[], size_t count, const char **result)
{
    *result = names[0];
    for (size_t i = 1; i < count; i++) {
        if (text_length(names[i]) < text_length(*result)) {
            *result = names[i];
        }
    }
}

int main(void)
{
    const char *names[] = {"Anna", "Christopher", "Bo", "Dora"};
    const char *shortest = "nobody";

    find_shortest(names, sizeof names / sizeof names[0], &shortest);
    printf("%s\n", shortest);
    return 0;
}
