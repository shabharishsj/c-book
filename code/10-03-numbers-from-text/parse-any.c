#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>

static bool parse_integer(const char *text, intmax_t low, intmax_t high,
                          intmax_t *result)
{
    char *end = NULL;

    errno = 0;
    intmax_t n = strtoimax(text, &end, 10);

    if (end == text || *end != '\0' || errno == ERANGE || n < low || n > high) {
        return false;
    }
    *result = n;
    return true;
}

int main(void)
{
    intmax_t n = 0;

    if (parse_integer("-129", INT8_MIN, INT8_MAX, &n)) {
        printf("fits into int8_t: %jd\n", n);
    }
    if (parse_integer("-129", INT16_MIN, INT16_MAX, &n)) {
        int16_t value = (int16_t)n;

        printf("fits into int16_t: %" PRId16 "\n", value);
    }
    return 0;
}
