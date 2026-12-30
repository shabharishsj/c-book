#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *const texts[] = {
        "21.5", "-.5", "1e3", "1e", "21,5",
        "0x10", "inf", "nano", "1e999", "1e-999"
    };

    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        char *end = NULL;

        errno = 0;
        double x = strtod(texts[i], &end);

        printf("%-7s %6g  left over [%s]%s\n", texts[i], x, end,
               errno == ERANGE ? "  ERANGE" : "");
    }
    return 0;
}
