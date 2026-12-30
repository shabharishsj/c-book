#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Joins the names with ", ". The caller frees the result.
   NULL if there is no memory. */
static char *join(const char *const names[], int count)
{
    size_t size = 1;                    /* for the end mark */

    for (int i = 0; i < count; i++) {
        size += strlen(names[i]) + 2;
    }

    char *result = malloc(size);

    if (result == NULL) {
        return NULL;
    }
    result[0] = '\0';
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            strcat(result, ", ");
        }
        strcat(result, names[i]);
    }
    return result;
}

int main(void)
{
    const char *const names[] = {"Ada", "Ben", "Cleo"};
    char *text = join(names, 3);

    if (text == NULL) {
        fprintf(stderr, "no memory\n");
        return EXIT_FAILURE;
    }
    printf("%s\n", text);
    free(text);
    return EXIT_SUCCESS;
}
