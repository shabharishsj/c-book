#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Copies the next field from *position to field, and moves *position behind it.
   Hands back false if there is no field left. A field that is too long becomes
   empty: half a number would look like a real one. */
bool next_field(const char **position, char separator, char *field, size_t size)
{
    const char *start = *position;

    if (start == NULL) {
        return false;
    }

    const char *end = strchr(start, separator);
    size_t length = end != NULL ? (size_t)(end - start) : strlen(start);

    if (length < size) {
        snprintf(field, size, "%.*s", (int)length, start);
    } else {
        field[0] = '\0';    /* too long */
    }
    *position = end != NULL ? end + 1 : NULL;
    return true;
}

int main(void)
{
    const char *line = "red;green;;blue";
    const char *position = line;
    char field[10] = "";

    while (next_field(&position, ';', field, sizeof field)) {
        printf("[%s]\n", field);
    }
    printf("line is still: [%s]\n", line);
    return 0;
}
