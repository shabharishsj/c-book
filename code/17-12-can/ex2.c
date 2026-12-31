#include <stdbool.h>
#include <stdio.h>

/* out needs as much room as in. */
static bool unstuff(const char *in, char *out)
{
    char before = '\0';
    int equal = 0;

    for (; *in != '\0'; in++) {
        if (equal == 5) {
            if (*in == before) {
                return false;                           /* six in a row */
            }
            equal = 1;                                  /* not copied, but counted */
        } else {
            equal = *in == before ? equal + 1 : 1;
            *out = *in;
            out++;
        }
        before = *in;
    }
    *out = '\0';
    return true;
}

int main(void)
{
    const char *const tests[] = {"00100000100011", "11111000001001", "0101", "0111111"};

    for (int i = 0; i < 4; i++) {
        char out[40];

        if (unstuff(tests[i], out)) {
            printf("%s\n", out);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
