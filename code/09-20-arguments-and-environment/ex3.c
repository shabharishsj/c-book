#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* Only a whole number from 0 to 10 counts. */
static bool parse_volume(const char *text, int *volume)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < 0 || value > 10) {
        return false;
    }
    *volume = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int volume = 5;
    const char *text = getenv("VOLUME");

    if (text != NULL) {
        parse_volume(text, &volume);        /* a wrong value changes nothing */
    }
    if (argc > 1 && !parse_volume(argv[1], &volume)) {
        fprintf(stderr, "Usage: volume [0-10]\n");
        return 2;
    }
    printf("volume %d\n", volume);
    return 0;
}
