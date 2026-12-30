#include <stdio.h>

void print_all(const char *texts[], size_t count)    /* or: const char **texts */
{
    for (size_t i = 0; i < count; i++) {
        printf("%s%s", i > 0 ? ", " : "", texts[i]);
    }
    printf("\n");
}

int main(void)
{
    const char *days[] = {"Mon", "Tue", "Wed"};

    print_all(days, 3);
    print_all(days + 1, 2);
    return 0;
}
