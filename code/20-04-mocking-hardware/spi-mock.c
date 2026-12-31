#include "spi-mock.h"

#include <stdio.h>
#include <string.h>

static char expected[200];
static char actual[200];

void spi_expect(const char *conversation)
{
    snprintf(expected, sizeof expected, "%s", conversation);
    actual[0] = '\0';
}

static void note(const char *what)
{
    size_t used = strlen(actual);

    snprintf(actual + used, sizeof actual - used, "%s%s", used > 0 ? " " : "", what);
}

void spi_select(void)
{
    note("S");
}

void spi_release(void)
{
    note("R");
}

void spi_send(uint8_t byte)
{
    char hex[3];

    snprintf(hex, sizeof hex, "%02X", byte);
    note(hex);
}

int spi_verify(void)
{
    if (strcmp(expected, actual) == 0) {
        return 1;
    }
    printf("  expected: %s\n", expected);
    printf("  got:      %s\n", actual);
    return 0;
}
