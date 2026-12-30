#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Joins the names with ", ". The caller frees the result. */
static char *join(const char *const names[], int count)
{
    size_t size = 0;
    char *result;

    for (int i = 0; i < count; i++) {
        size += strlen(names[i]) + 2;
    }
    result = malloc(size);
    for (int i = 0; i <= count - 1; i++) {
        strcat(result, names[i]);
        strcat(result, " ,");
    }
    return result;
}

int main(void)
{
    const char *const names[] = {"Ada", "Ben", "Cleo"};

    printf("%s\n", join(names, 3));
    return 0;
}
