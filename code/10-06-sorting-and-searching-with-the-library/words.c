#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare_strings(const void *a, const void *b)
{
    const char *const *x = a;
    const char *const *y = b;

    return strcmp(*x, *y);
}

int main(void)
{
    const char *words[] = {"pear", "apple", "fig"};

    qsort(words, 3, sizeof words[0], compare_strings);
    printf("%s %s %s\n", words[0], words[1], words[2]);
    return 0;
}
