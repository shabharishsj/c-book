#include <stdio.h>

void swap_texts(const char **a, const char **b)
{
    const char *kept = *a;

    *a = *b;
    *b = kept;
}

int main(void)
{
    const char *names[] = {"Christopher", "Al"};

    swap_texts(&names[0], &names[1]);
    printf("%s %s\n", names[0], names[1]);
    return 0;
}
