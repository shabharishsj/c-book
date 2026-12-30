#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Is text a number from 0 to max, and nothing else? */
static bool parse_u32(const char *text, uint32_t max, uint32_t *result)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;                   /* sign, space, letter or empty */
    }

    char *end = NULL;

    errno = 0;
    unsigned long long n = strtoull(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || n > max) {
        return false;
    }
    *result = (uint32_t)n;
    return true;
}

int main(void)
{
    uint32_t n = 7;

    assert(parse_u32("0", 100, &n) && n == 0);
    assert(parse_u32("4294967295", UINT32_MAX, &n) && n == UINT32_MAX);
    assert(!parse_u32("4294967296", UINT32_MAX, &n));
    assert(!parse_u32("99999999999999999999999", UINT32_MAX, &n));
    assert(!parse_u32("101", 100, &n));
    assert(!parse_u32("-1", 100, &n));
    assert(!parse_u32("", 100, &n));
    assert(!parse_u32("5 ", 100, &n));
    assert(n == UINT32_MAX);            /* a failure leaves it alone */
    printf("All tests passed.\n");
    return 0;
}
