#include <stdbool.h>
#include <stdio.h>
#include <string.h>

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

int average_line(const char *line, double *average)
{
    char field[32] = "";
    double total = 0.0;
    int count = 0;

    while (next_field(&line, ',', field, sizeof field)) {
        double value = 0.0;
        char extra = '\0';

        if (sscanf(field, "%lf%c", &value, &extra) == 1) {
            total += value;
            count++;
        }
    }
    if (count > 0) {
        *average = total / count;
    }
    return count;
}

int main(void)
{
    const char *lines[] = {"1.5,2.5,,4.0", ",,", "", "7", "1,x,3,4z"};

    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        double average = 0.0;
        int count = average_line(lines[i], &average);

        if (count > 0) {
            printf("%d %.2f\n", count, average);
        } else {
            printf("%d\n", count);
        }
    }
    return 0;
}
