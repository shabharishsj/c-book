#include <stdbool.h>
#include <stdio.h>

enum { QUIET = 3 };

int main(void)
{
    const char *wire = "110010000110011111";
    bool down = false;
    int different = 0;

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        bool raw = wire[ms] == '0';

        different = raw == down ? 0 : different + 1;
        if (different == QUIET) {
            down = raw;
            different = 0;
            printf("%d: %s\n", ms, down ? "pressed" : "released");
        }
    }
    return 0;
}
