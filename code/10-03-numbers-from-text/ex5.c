#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

/* "21.5" -> 215. One digit behind the point at most, up to 999.9. */
static bool parse_tenths(const char *text, int *tenths)
{
    bool negative = *text == '-';

    if (negative) {
        text++;
    }
    if (!isdigit((unsigned char)*text)) {
        return false;
    }

    int n = 0;

    while (isdigit((unsigned char)*text)) {
        n = n * 10 + (*text - '0');
        if (n > 999) {
            return false;
        }
        text++;
    }
    n *= 10;
    if (*text == '.') {
        text++;
        if (!isdigit((unsigned char)*text)) {
            return false;
        }
        n += *text - '0';
        text++;
    }
    if (*text != '\0') {
        return false;
    }
    *tenths = negative ? -n : n;
    return true;
}

int main(void)
{
    const char *const bad[] = {
        "", "-", ".", "5.", ".5", "21.55", "21,5", "1000", "+3", " 3"
    };
    int t = 0;

    assert(parse_tenths("21.5", &t) && t == 215);
    assert(parse_tenths("-0.5", &t) && t == -5);
    assert(parse_tenths("7", &t) && t == 70);
    assert(parse_tenths("999.9", &t) && t == 9999);
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        assert(!parse_tenths(bad[i], &t));
    }
    printf("All tests passed.\n");
    return 0;
}
